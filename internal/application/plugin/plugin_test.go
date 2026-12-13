package plugin

import (
	"context"
	"errors"
	"testing"

	domainplugin "github.com/cgcodeboy/cfd-forge/internal/domain/plugin"
	"github.com/cgcodeboy/cfd-forge/internal/testutil"
)

func TestPluginLifecycle(t *testing.T) {
	repos, uow := testutil.OpenDB(t)
	service := New(repos, uow)
	ctx := context.Background()
	p, err := service.Install(ctx, InstallInput{ID: "L4-X", Name: "x", Version: "1", Layer: "L4", ABI: "1.2", Signed: true})
	if err != nil {
		t.Fatal(err)
	}
	if !p.Enabled {
		t.Fatal("new plugin should be enabled")
	}
	if _, err := service.Install(ctx, InstallInput{ID: "L4-X", Name: "x", Version: "1", Layer: "L4", ABI: "1.2"}); !errors.Is(err, domainplugin.ErrAlreadyExists) {
		t.Fatalf("expected duplicate error, got %v", err)
	}
	if _, err := service.Disable(ctx, "L4-X"); err != nil {
		t.Fatal(err)
	}
	plugins, err := service.List(ctx)
	if err != nil || len(plugins) != 1 || plugins[0].Enabled {
		t.Fatalf("disable failed: %+v %v", plugins, err)
	}
	if _, err := service.Enable(ctx, "L4-X"); err != nil {
		t.Fatal(err)
	}
	plugins, _ = service.List(ctx)
	if !plugins[0].Enabled {
		t.Fatal("enable failed")
	}
	list, err := service.List(ctx)
	if err != nil || len(list) != 1 {
		t.Fatalf("list = %d %v", len(list), err)
	}
	if err := service.Uninstall(ctx, "L4-X"); err != nil {
		t.Fatal(err)
	}
	plugins, _ = service.List(ctx)
	if len(plugins) != 0 {
		t.Fatalf("expected empty list, got %+v", plugins)
	}
}
