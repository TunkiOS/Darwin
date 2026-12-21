// test_gcc8917.c - the msm8917 gcc provider against a fake clock controller: which registers each of the
// adreno 308's clocks and its power domain drive, and the order the domain comes up in
// Copyright (c) 2026 The PureDarwin Project, SPDX-License-Identifier: MPL-2.0 OR BSD-2-Clause OR MIT
#include "test.h"

#include "../pd_msm_gcc8917.c"

// what pd_msm_gcc8917_register handed the provider tables
static const struct pd_clk_ops *sClk;
static const struct pd_power_ops *sPower;
static const char *sClkCompat, *sPowerCompat;

int
pd_clk_provider_add(const char *compatible, const struct pd_clk_ops *ops, void *priv)
{
    sClkCompat = compatible;
    sClk = ops;
    return (0);
}

int
pd_power_provider_add(const char *compatible, const struct pd_power_ops *ops, void *priv)
{
    sPowerCompat = compatible;
    sPower = ops;
    return (0);
}

// the msm8917 binding's ids for what the gpu and its iommu name
enum {
    BIMC_GFX = 31, BIMC_GPU = 32, GFX_TCU = 99, OXILI_AHB = 115, OXILI_GFX3D = 116,
    SMMU_CFG = 126, GFX3D_SRC = 138, OXILI_GX_GDSC = 3,
};

// a fake gcc: branches stop reading as off once enabled or voted for, an rcg update completes at
// once, the gdsc powers on when its collapse bit clears. stuck_reg never answers
static struct {
    struct device_node *np;
    struct fake_win *w;
    u32 stuck_reg;
    bool clamped_at_power_on;   // the clamp was still on when the gdsc was told to power on
    int power_ons;
} G;

static bool
is_branch(u32 off)
{
    for (int i = 0; i < nitems(sClocks); i++) {
        if (sClocks[i].kind == K_BRANCH && sClocks[i].reg == off)
            return (true);
    }
    return (false);
}

static void
gcc_hook(struct fake_win *w, u32 off, u32 v)
{
    if (off == G.stuck_reg)
        return;
    if (is_branch(off))
        fake_reg_set(w, off, (v & CBCR_EN) != 0 ? v & ~CBCR_OFF : v | CBCR_OFF);
    if (off == APCS_VOTE) {
        for (int i = 0; i < nitems(sClocks); i++) {
            const struct gcc8917_clk *c = &sClocks[i];
            u32 halt;

            if (c->kind != K_VOTED || c->reg == G.stuck_reg)
                continue;
            halt = fake_reg(w, c->reg);
            fake_reg_set(w, c->reg, (v & (1u << c->vote_bit)) != 0 ? halt & ~CBCR_OFF : halt | CBCR_OFF);
        }
    }
    if (off == 0x59000 && (v & RCG_UPDATE) != 0)
        fake_reg_set(w, off, v & ~RCG_UPDATE);
    if (off == 0x5901c) {
        if ((v & GDSC_COLLAPSE) == 0) {
            G.power_ons++;
            G.clamped_at_power_on = (fake_reg(w, 0x5b00c) & CLAMP_ON) != 0;
            fake_reg_set(w, off, v | GDSC_PWR_ON);
        } else {
            fake_reg_set(w, off, v & ~GDSC_PWR_ON);
        }
    }
}

static void
setup(void)
{
    memset(&G, 0, sizeof(G));
    sGcc = NULL;        // the last test's window is gone
    sClk = NULL;
    sPower = NULL;
    G.np = fake_node("clock-controller@1800000", "qcom,gcc-msm8917");
    G.w = fake_node_win(G.np, 0x80000);
    G.w->on_write = gcc_hook;
    // out of reset: branches off, the gdsc collapsed and clamped
    for (int i = 0; i < nitems(sClocks); i++) {
        if (sClocks[i].kind != K_RCG)
            fake_reg_set(G.w, sClocks[i].reg, CBCR_OFF);
    }
    fake_reg_set(G.w, 0x5901c, GDSC_COLLAPSE);
    fake_reg_set(G.w, 0x5b00c, CLAMP_ON);
    pd_msm_gcc8917_register();
}

static void *
clk(u32 id)
{
    struct of_phandle_args a = { .np = G.np, .args_count = 1, .args = { id } };

    return (sClk->xlate(NULL, &a));
}

static void *
domain(u32 id)
{
    struct of_phandle_args a = { .np = G.np, .args_count = 1, .args = { id } };

    return (sPower->xlate(NULL, &a));
}

TEST(registers_for_the_msm8917_gcc)
{
    setup();
    CHECK(sClk != NULL && sPower != NULL);
    CHECK(sClkCompat != NULL && strcmp(sClkCompat, "qcom,gcc-msm8917") == 0);
    CHECK(sPowerCompat != NULL && strcmp(sPowerCompat, "qcom,gcc-msm8917") == 0);
}

// every clock the gpu and iommu nodes list is described, other ids are refused
TEST(describes_the_gpu_and_iommu_clocks)
{
    static const u32 ids[] = { BIMC_GFX, BIMC_GPU, GFX_TCU, OXILI_AHB, OXILI_GFX3D, SMMU_CFG, GFX3D_SRC };

    setup();
    for (int i = 0; i < nitems(ids); i++)
        CHECK(clk(ids[i]) != NULL);
    CHECK(clk(0) == NULL);
    CHECK(clk(105) == NULL);    // msm8916's oxili gmem, which msm8917 lacks
    CHECK(domain(OXILI_GX_GDSC) != NULL);
    CHECK(domain(5) == NULL);   // msm8916's oxili domain id
}

TEST(branches_enable_through_their_own_register)
{
    static const struct { u32 id, reg; } b[] = {
        { BIMC_GFX, 0x59034 }, { BIMC_GPU, 0x59030 }, { OXILI_AHB, 0x59028 }, { OXILI_GFX3D, 0x59020 },
    };

    setup();
    for (int i = 0; i < nitems(b); i++) {
        void *c = clk(b[i].id);

        CHECK_EQ(sClk->enable(c), 0);
        CHECK_EQ(fake_reg(G.w, b[i].reg), CBCR_EN);
        sClk->disable(c);
        CHECK_EQ(fake_reg(G.w, b[i].reg) & CBCR_EN, 0);
    }
}

// the iommu's clocks are shared with other masters: a vote, then their halt bits
TEST(iommu_clocks_are_voted_for)
{
    setup();
    CHECK_EQ(sClk->enable(clk(SMMU_CFG)), 0);
    CHECK_EQ(fake_reg(G.w, APCS_VOTE), 1u << 12);
    CHECK_EQ(fake_reg(G.w, 0x12038) & CBCR_OFF, 0);
    CHECK_EQ(sClk->enable(clk(GFX_TCU)), 0);
    CHECK_EQ(fake_reg(G.w, APCS_VOTE), (1u << 12) | (1u << 2));
    CHECK_EQ(fake_reg(G.w, 0x12020) & CBCR_OFF, 0);
    sClk->disable(clk(SMMU_CFG));
    CHECK_EQ(fake_reg(G.w, APCS_VOTE), 1u << 2);
}

TEST(a_branch_that_stays_off_times_out)
{
    setup();
    G.stuck_reg = 0x59020;
    CHECK_EQ(sClk->enable(clk(OXILI_GFX3D)), -ETIMEDOUT);
}

// the driver asks for the chip's top rate, 598 MHz: without gpll3 the root settles on gpll0 / 2
TEST(gfx3d_root_runs_from_gpll0)
{
    void *c;

    setup();
    c = clk(GFX3D_SRC);
    CHECK_EQ(sClk->round_rate(c, 598000000), 400000000);
    CHECK_EQ(sClk->round_rate(c, 399999999), 200000000);
    CHECK_EQ(sClk->round_rate(c, 1), 50000000);
    CHECK_EQ(sClk->set_rate(c, 598000000), 0);
    CHECK_EQ(fake_reg(G.w, 0x59004), 0x103);   // source 1, divide by 2
    CHECK_EQ(fake_reg(G.w, 0x59000) & RCG_UPDATE, 0);
    CHECK_EQ(sClk->get_rate(c), 400000000);
    CHECK_EQ(sClk->set_rate(c, 50000000), 0);
    CHECK_EQ(fake_reg(G.w, 0x59004), 0x11f);
    CHECK_EQ(sClk->get_rate(c), 50000000);
    // branches have no rate of their own
    CHECK_EQ(sClk->round_rate(clk(OXILI_GFX3D), 400000000), 0);
}

// the clamp comes off before the domain powers on, and goes back on after it collapses
TEST(oxili_gx_powers_on_unclamped)
{
    void *d;

    setup();
    d = domain(OXILI_GX_GDSC);
    CHECK_EQ(sPower->power_on(d), 0);
    CHECK_EQ(G.power_ons, 1);
    CHECK(!G.clamped_at_power_on);
    CHECK_EQ(fake_reg(G.w, 0x5901c) & (GDSC_COLLAPSE | GDSC_PWR_ON), GDSC_PWR_ON);
    CHECK_EQ(fake_reg(G.w, 0x5b00c) & CLAMP_ON, 0);
    CHECK_EQ(sPower->power_off(d), 0);
    CHECK_EQ(fake_reg(G.w, 0x5901c) & GDSC_COLLAPSE, GDSC_COLLAPSE);
    CHECK_EQ(fake_reg(G.w, 0x5b00c) & CLAMP_ON, CLAMP_ON);
}

TEST(a_domain_that_never_powers_on_times_out)
{
    setup();
    G.stuck_reg = 0x5901c;
    CHECK_EQ(sPower->power_on(domain(OXILI_GX_GDSC)), -ETIMEDOUT);
}

TEST_MAIN("gcc8917",
    T(registers_for_the_msm8917_gcc),
    T(describes_the_gpu_and_iommu_clocks),
    T(branches_enable_through_their_own_register),
    T(iommu_clocks_are_voted_for),
    T(a_branch_that_stays_off_times_out),
    T(gfx3d_root_runs_from_gpll0),
    T(oxili_gx_powers_on_unclamped),
    T(a_domain_that_never_powers_on_times_out))
