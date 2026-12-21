// test_a3xx.c - the a3xx chips: which pd_msm_info each compatible picks, what it reports to userspace,
// and the per-chip register init and cp start against a fake gpu
// Copyright (c) 2026 The PureDarwin Project, SPDX-License-Identifier: MPL-2.0 OR BSD-2-Clause OR MIT
#include "test.h"

#include "../pd_msm_a3xx.c"
#include "../pd_msm_chips.c"

// the a6xx generation the a690's and a618's entries point at, not run here
const struct pd_msm_gpu_funcs pd_msm_a6xx_funcs;
struct a6xx_chip { int unused; };
const struct a6xx_chip a6xx_chip_a618;

// the match data of_device_get_match_data would return for a node whose compatible is compat
static const struct pd_msm_info *
match(const char *compat)
{
    for (const struct of_device_id *m = pd_msm_match; m->compatible[0] != '\0'; m++) {
        if (strcmp(m->compatible, compat) == 0)
            return (m->data);
    }
    return (NULL);
}

// the msm8917's adreno, by the compatible spelling its chip id and by its marketing name: the ids the
// reference driver reports, since userspace looks the chip up by them
TEST(adreno_308_reports_the_reference_ids)
{
    const struct pd_msm_info *i = match("qcom,adreno-306.32");

    CHECK(i != NULL);
    if (i == NULL)
        return;
    CHECK(match("qcom,adreno-308.0") == i);
    CHECK_EQ(i->chip_id, 0x03000620);
    CHECK_EQ(i->gpu_id, 308);
    CHECK_EQ(i->gmem_size, 128 * 1024);
    CHECK_EQ(i->gmem_base, 0x100000);
    CHECK_EQ(i->max_freq, 598000000);
    CHECK(i->funcs == &pd_msm_a3xx_funcs);
    CHECK(i->core_clk != NULL && strcmp(i->core_clk, "gfx3d") == 0);
    // a3xx: 32-bit addresses, one space shared with the kernel, no a6xx parameters
    CHECK(i->va_end <= 0x100000000ull && i->va_start < i->va_end);
    CHECK_EQ(i->kva_start, 0);
    CHECK_EQ(i->uche_trap_base, 0);
}

// the msm8916's stays what it was, and is a different chip
TEST(adreno_306_is_unchanged)
{
    const struct pd_msm_info *i = match("qcom,adreno-306.0");

    CHECK(i != NULL);
    if (i == NULL)
        return;
    CHECK(i != match("qcom,adreno-306.32"));
    CHECK_EQ(i->chip_id, 0x03000600);
    CHECK_EQ(i->gpu_id, 307);
    CHECK_EQ(i->gmem_size, 128 * 1024);
    CHECK_EQ(i->max_freq, 400000000);
    CHECK(i->funcs == &pd_msm_a3xx_funcs);
}

TEST(unknown_compatibles_match_nothing)
{
    CHECK(match("qcom,adreno") == NULL);
    CHECK(match("qcom,adreno-308.32") == NULL);
    CHECK(match("qcom,adreno-306.2") == NULL);
    CHECK(match("qcom,adreno-690.0") != NULL);
}

// a cp that consumes the ring the moment the write pointer moves
static void
cp_write_hook(struct fake_win *w, u32 off, u32 v)
{
    if (off == CP_RB_WPTR * 4)
        fake_reg_set(w, CP_RB_RPTR * 4, v);
}

static const u32 sPm4[] = { 0xdead0001, 0x11111111, 0x22222222, 0x33333333 };
static const u32 sPfp[] = { 0xdead0002, 0x44444444, 0x55555555 };

static struct platform_device sPdev;
static struct pd_msm_dev sDev;

static struct pd_msm_dev *
start(const struct pd_msm_info *info, struct fake_win **gpu)
{
    memset(&sDev, 0, sizeof(sDev));
    sDev.pdev = &sPdev;
    sDev.info = info;
    *gpu = fake_win_new("gpu", 0x20000);
    (*gpu)->on_write = cp_write_hook;
    sDev.gpu.mmio = (*gpu)->mem;
    fake_firmware("qcom/a300_pm4.fw", sPm4, sizeof(sPm4));
    fake_firmware("qcom/a300_pfp.fw", sPfp, sizeof(sPfp));
    CHECK_EQ(a3xx_init(&sDev), 0);
    CHECK_EQ(a3xx_start(&sDev), 0);
    return (&sDev);
}

// the vbif's outstanding request limits are the one init difference between the two: 16 on the 308,
// 10 on the 306, the rest is the same sequence
TEST(adreno_308_start_sets_its_vbif_limits)
{
    struct fake_win *gpu;

    start(match("qcom,adreno-306.32"), &gpu);
    CHECK_EQ(fake_reg(gpu, VBIF_OUT_RD_LIM_CONF0 * 4), 0x10);
    CHECK_EQ(fake_reg(gpu, VBIF_OUT_WR_LIM_CONF0 * 4), 0x10);
    CHECK_EQ(fake_reg(gpu, VBIF_ROUND_ROBIN_QOS_ARB * 4), 0x3);
    CHECK_EQ(fake_reg(gpu, RBBM_CLOCK_CTL * 4), 0xaaaaaaaa);
    CHECK_EQ(fake_reg(gpu, CP_QUEUE_THRESHOLDS * 4), 0x000e0602);
}

TEST(adreno_306_start_keeps_its_vbif_limits)
{
    struct fake_win *gpu;

    start(match("qcom,adreno-306.0"), &gpu);
    CHECK_EQ(fake_reg(gpu, VBIF_OUT_RD_LIM_CONF0 * 4), 0xa);
    CHECK_EQ(fake_reg(gpu, VBIF_OUT_WR_LIM_CONF0 * 4), 0xa);
}

// the a300 microcode is what both load, past its header word; the cp then takes its init packet
TEST(adreno_308_loads_a300_microcode_and_starts_the_cp)
{
    struct fake_win *gpu;
    struct pd_msm_dev *mdev = start(match("qcom,adreno-306.32"), &gpu);
    const u32 *ring = mdev->gpu.ring->cpu;

    // the data ports keep the last word written
    CHECK_EQ(fake_reg(gpu, CP_ME_RAM_DATA * 4), sPm4[nitems(sPm4) - 1]);
    CHECK_EQ(fake_reg(gpu, CP_PFP_UCODE_DATA * 4), sPfp[nitems(sPfp) - 1]);
    CHECK_EQ(fake_reg(gpu, CP_ME_CNTL * 4), 0);
    CHECK_EQ(ring[0], PKT3(CP_ME_INIT, nitems(kMeInit)));
    CHECK_EQ(fake_reg(gpu, CP_RB_WPTR * 4), 1 + nitems(kMeInit));
    CHECK_EQ(fake_reg(gpu, CP_RB_BASE * 4), (u32)mdev->gpu.ring->iova);
}

TEST(missing_microcode_fails_the_start)
{
    struct fake_win *gpu = fake_win_new("gpu", 0x20000);

    memset(&sDev, 0, sizeof(sDev));
    sDev.pdev = &sPdev;
    sDev.info = match("qcom,adreno-306.32");
    sDev.gpu.mmio = gpu->mem;
    fake_firmware("qcom/a300_pm4.fw", sPm4, sizeof(sPm4));
    CHECK_EQ(a3xx_init(&sDev), 0);
    CHECK_EQ(a3xx_start(&sDev), -ENOENT);
    CHECK_EQ(fake_reg(gpu, VBIF_OUT_RD_LIM_CONF0 * 4), 0);
}

TEST_MAIN("a3xx",
    T(adreno_308_reports_the_reference_ids),
    T(adreno_306_is_unchanged),
    T(unknown_compatibles_match_nothing),
    T(adreno_308_start_sets_its_vbif_limits),
    T(adreno_306_start_keeps_its_vbif_limits),
    T(adreno_308_loads_a300_microcode_and_starts_the_cp),
    T(missing_microcode_fails_the_start))
