// pd_msm_gcc8917.c - msm8917 global clock controller: the adreno 308's and its iommu's clocks and the oxili gx
// power domain. The register model is msm8916's (pd_msm_gcc8916.c), at the msm8917's offsets
// Copyright (c) 2026 The PureDarwin Project, SPDX-License-Identifier: MPL-2.0 OR BSD-2-Clause OR MIT

#include <linux/kernel.h>
#include <linux/io.h>
#include <linux/delay.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/pd_providers.h>

#include "pd_msm.h"

// branch: bit 0 enable, bit 31 clock off. rcg: bit 0 of the command register latches the
// configuration that follows it, whose bits 10:8 pick the source and 4:0 hold 2 * divider - 1.
// gdsc: bit 0 collapses the domain, bit 31 reads back power on
#define CBCR_EN		(1u << 0)
#define CBCR_OFF	(1u << 31)
#define RCG_UPDATE	(1u << 0)
#define RCG_CFG_MASK	0x71fu
#define GDSC_COLLAPSE	(1u << 0)
#define GDSC_PWR_ON	(1u << 31)
#define CLAMP_ON	(1u << 0)
// the apps processor's vote register for branches other masters share
#define APCS_VOTE	0x4500c

enum { K_BRANCH, K_VOTED, K_RCG };

// a clock by its id in the device tree's clocks lists (the msm8917 gcc binding's numbers)
struct gcc8917_clk {
	u32	id;
	int	kind;
	u32	reg;		// the branch's cbcr, or the rcg's command register
	u32	vote_bit;	// voted branches: their bit in APCS_VOTE
	const char *name;
};

static const struct gcc8917_clk sClocks[] = {
	{ 31,  K_BRANCH, 0x59034, 0,  "bimc_gfx" },
	{ 32,  K_BRANCH, 0x59030, 0,  "bimc_gpu" },
	{ 99,  K_VOTED,  0x12020, 2,  "gfx_tcu" },
	{ 115, K_BRANCH, 0x59028, 0,  "oxili_ahb" },
	{ 116, K_BRANCH, 0x59020, 0,  "oxili_gfx3d" },
	{ 126, K_VOTED,  0x12038, 12, "smmu_cfg" },
	{ 138, K_RCG,    0x59000, 0,  "gfx3d_clk_src" },
};

// gfx3d_clk_src's rates from gpll0 (source 1, 800 MHz), which runs from boot. The operating points
// above 400 MHz come from gpll3, which would have to be programmed first
static const struct { unsigned long rate; u32 cfg; } sGfx3dRates[] = {
	{ 50000000, 0x11f },		// / 16
	{ 200000000, 0x107 },		// / 4
	{ 400000000, 0x103 },		// / 2
};

// a power domain by its id in power-domains lists. The oxili gx domain's i/o clamp is released before
// it powers on and set again after it collapses
struct gcc8917_domain {
	u32	id;
	u32	reg;
	u32	clamp;
};

static const struct gcc8917_domain sDomains[] = {
	{ 3, 0x5901c, 0x5b00c },	// oxili gx
};

static void __iomem *sGcc;

static void __iomem *
gcc_base(const struct of_phandle_args *spec)
{
	if (sGcc == NULL)
		sGcc = of_iomap(spec->np, 0);
	return (sGcc);
}

static bool
poll(u32 reg, u32 mask, u32 want, int us)
{
	for (int i = 0; i < us; i += 10) {
		if ((readl((u8 __iomem *)sGcc + reg) & mask) == want)
			return (true);
		udelay(10);
	}
	printf("pd gcc8917: 0x%05x stuck at 0x%08x\n", reg, readl((u8 __iomem *)sGcc + reg));
	return (false);
}

static void
rmw(u32 reg, u32 clear, u32 set)
{
	u8 __iomem *a = (u8 __iomem *)sGcc + reg;

	writel((readl(a) & ~clear) | set, a);
}

static void *
gcc_clk_xlate(void *priv, const struct of_phandle_args *spec)
{
	if (spec->args_count < 1 || gcc_base(spec) == NULL)
		return (NULL);
	for (int i = 0; i < nitems(sClocks); i++) {
		if (sClocks[i].id == spec->args[0])
			return ((void *)&sClocks[i]);
	}
	printf("pd gcc8917: clock %u is not described\n", spec->args[0]);
	return (NULL);
}

static int
gcc_clk_enable(void *hw)
{
	const struct gcc8917_clk *c = hw;

	switch (c->kind) {
	case K_BRANCH:
		rmw(c->reg, 0, CBCR_EN);
		break;
	case K_VOTED:
		rmw(APCS_VOTE, 0, 1u << c->vote_bit);
		break;
	default:
		// a root runs while a branch under it does
		return (0);
	}
	return (poll(c->reg, CBCR_OFF, 0, 2000) ? 0 : -ETIMEDOUT);
}

static void
gcc_clk_disable(void *hw)
{
	const struct gcc8917_clk *c = hw;

	if (c->kind == K_BRANCH)
		rmw(c->reg, CBCR_EN, 0);
	else if (c->kind == K_VOTED)
		rmw(APCS_VOTE, 1u << c->vote_bit, 0);
}

// the highest rate at or below the one asked for, the lowest if none is
static long
gcc_clk_round(void *hw, unsigned long rate)
{
	const struct gcc8917_clk *c = hw;
	unsigned long best = sGfx3dRates[0].rate;

	if (c->kind != K_RCG)
		return (0);
	for (int i = 0; i < nitems(sGfx3dRates); i++) {
		if (sGfx3dRates[i].rate <= rate)
			best = sGfx3dRates[i].rate;
	}
	return (best);
}

static int
gcc_clk_set(void *hw, unsigned long rate)
{
	const struct gcc8917_clk *c = hw;
	unsigned long r = gcc_clk_round(hw, rate);

	if (c->kind != K_RCG)
		return (0);
	for (int i = 0; i < nitems(sGfx3dRates); i++) {
		if (sGfx3dRates[i].rate != r)
			continue;
		writel(sGfx3dRates[i].cfg, (u8 __iomem *)sGcc + c->reg + 4);
		rmw(c->reg, 0, RCG_UPDATE);
		return (poll(c->reg, RCG_UPDATE, 0, 2000) ? 0 : -ETIMEDOUT);
	}
	return (-EINVAL);
}

static unsigned long
gcc_clk_rate(void *hw)
{
	const struct gcc8917_clk *c = hw;
	u32 cfg;

	if (c->kind != K_RCG)
		return (0);
	cfg = readl((u8 __iomem *)sGcc + c->reg + 4) & RCG_CFG_MASK;
	for (int i = 0; i < nitems(sGfx3dRates); i++) {
		if (sGfx3dRates[i].cfg == cfg)
			return (sGfx3dRates[i].rate);
	}
	return (0);
}

static const struct pd_clk_ops sClkOps = {
	.xlate = gcc_clk_xlate,
	.enable = gcc_clk_enable,
	.disable = gcc_clk_disable,
	.set_rate = gcc_clk_set,
	.get_rate = gcc_clk_rate,
	.round_rate = gcc_clk_round,
};

static void *
gcc_pd_xlate(void *priv, const struct of_phandle_args *spec)
{
	if (spec->args_count < 1 || gcc_base(spec) == NULL)
		return (NULL);
	for (int i = 0; i < nitems(sDomains); i++) {
		if (sDomains[i].id == spec->args[0])
			return ((void *)&sDomains[i]);
	}
	printf("pd gcc8917: power domain %u is not described\n", spec->args[0]);
	return (NULL);
}

static int
gcc_pd_on(void *hw)
{
	const struct gcc8917_domain *d = hw;

	rmw(d->clamp, CLAMP_ON, 0);
	rmw(d->reg, GDSC_COLLAPSE, 0);
	return (poll(d->reg, GDSC_PWR_ON, GDSC_PWR_ON, 10000) ? 0 : -ETIMEDOUT);
}

static int
gcc_pd_off(void *hw)
{
	const struct gcc8917_domain *d = hw;

	rmw(d->reg, 0, GDSC_COLLAPSE);
	rmw(d->clamp, 0, CLAMP_ON);
	return (0);
}

static const struct pd_power_ops sPowerOps = {
	.xlate = gcc_pd_xlate,
	.power_on = gcc_pd_on,
	.power_off = gcc_pd_off,
};

void
pd_msm_gcc8917_register(void)
{
	pd_clk_provider_add("qcom,gcc-msm8917", &sClkOps, NULL);
	pd_power_provider_add("qcom,gcc-msm8917", &sPowerOps, NULL);
}
