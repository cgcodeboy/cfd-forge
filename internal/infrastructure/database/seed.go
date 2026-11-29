package database

import (
	"context"
	"errors"

	"github.com/cgcodeboy/cfd-forge/internal/application/port"
	domainplugin "github.com/cgcodeboy/cfd-forge/internal/domain/plugin"
	domainsimulation "github.com/cgcodeboy/cfd-forge/internal/domain/simulation"
	"github.com/cgcodeboy/cfd-forge/internal/domain/tenant"
)

// SeedDemo inserts a small demo project when the database is empty.
func SeedDemo(ctx context.Context, repos port.Repositories) error {
	simulations, err := repos.Simulations.List(ctx, tenant.DefaultID)
	if err != nil {
		return err
	}
	if len(simulations) == 0 {
		demo := []struct {
			name    string
			pack    string
			mesh    string
			cores   int
			backend string
		}{
			{"wing_aoa4_rans", "外流气动", "2.4M hex", 512, "CPU"},
			{"truck_yaw2", "外流气动", "5.2M hex", 2048, "CPU"},
			{"compressor_stage", "叶轮机械", "4.1M hex", 1024, "CPU"},
		}
		for _, item := range demo {
			sim, err := domainsimulation.New(tenant.DefaultID, item.name, item.pack, item.mesh, item.cores, item.backend)
			if err != nil {
				return err
			}
			sim.MarkReady()
			if err := repos.Simulations.Create(ctx, sim); err != nil {
				return err
			}
		}
	}

	plugins := []struct {
		id, name, version, layer, description string
	}{
		{"L4-TURB", "湍流/转捩", "1.2.0", "L4", "RANS / DES / LES 闭包"},
		{"L5-CHT", "流–热", "0.6.0", "L5", "共轭传热界面交换"},
		{"L6-AERO", "外流气动包", "0.8.0", "L6", "风洞模板与 Cd/Cl/Cm"},
		{"L6-TURBO", "叶轮机械包", "0.5.0", "L6", "旋转域与效率指标"},
		{"L6-MIX", "混合过程包", "0.7.2", "L6", "搅拌与混合时间"},
	}
	for _, item := range plugins {
		_, err := repos.Plugins.GetByID(ctx, item.id)
		if err == nil {
			continue
		}
		if !errors.Is(err, domainplugin.ErrNotFound) {
			return err
		}
		p, err := domainplugin.New(item.id, item.name, item.version, item.layer, domainplugin.HostABI, true, item.description)
		if err != nil {
			return err
		}
		if err := repos.Plugins.Create(ctx, p); err != nil {
			return err
		}
	}
	return nil
}
