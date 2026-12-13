package plugin

import (
	"crypto/ed25519"
	"os"
	"path/filepath"
	"testing"
)

func TestBuildAndVerifyPackage(t *testing.T) {
	publicKey, privateKey, err := ed25519.GenerateKey(nil)
	if err != nil {
		t.Fatal(err)
	}
	root := t.TempDir()
	if err := os.WriteFile(filepath.Join(root, "manifest.json"), []byte(`{"id":"L4-X","name":"x","version":"1","layer":"L4","abi":"1.2"}`), 0o644); err != nil {
		t.Fatal(err)
	}
	if err := os.WriteFile(filepath.Join(root, "plugin.so"), []byte("binary"), 0o644); err != nil {
		t.Fatal(err)
	}
	output := filepath.Join(t.TempDir(), "plugin.cfpkg")
	if err := BuildPackage(root, output, privateKey); err != nil {
		t.Fatal(err)
	}
	manifest, err := VerifyPackage(output, publicKey)
	if err != nil {
		t.Fatal(err)
	}
	if manifest.ID != "L4-X" || manifest.Files["plugin.so"] == "" {
		t.Fatalf("unexpected manifest: %+v", manifest)
	}
	otherPublic, _, _ := ed25519.GenerateKey(nil)
	if _, err := VerifyPackage(output, otherPublic); err != ErrBadSignature {
		t.Fatalf("wrong key error = %v", err)
	}
}
