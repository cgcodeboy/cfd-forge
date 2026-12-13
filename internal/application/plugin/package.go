package plugin

import (
	"archive/zip"
	"crypto/ed25519"
	"crypto/sha256"
	"encoding/hex"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"os"
	"path/filepath"
	"sort"
	"strings"
)

var (
	ErrInvalidPackage = errors.New("invalid plugin package")
	ErrBadSignature   = errors.New("plugin package signature is invalid")
)

// PackageManifest is the signed metadata of a .cfpkg archive.
type PackageManifest struct {
	ID       string            `json:"id"`
	Name     string            `json:"name"`
	Version  string            `json:"version"`
	Layer    string            `json:"layer"`
	ABI      string            `json:"abi"`
	Files    map[string]string `json:"files"` // relative path -> sha256 hex
	Checksum string            `json:"checksum"`
}

// BuildPackage creates a signed .cfpkg zip from a directory. The directory
// must contain a manifest.json with ID/Name/Version/Layer/ABI. All other files
// are hashed and embedded under files/.
func BuildPackage(root, output string, privateKey ed25519.PrivateKey) error {
	if len(privateKey) != ed25519.PrivateKeySize {
		return errors.New("private key must be ed25519")
	}
	raw, err := os.ReadFile(filepath.Join(root, "manifest.json"))
	if err != nil {
		return fmt.Errorf("read manifest: %w", err)
	}
	var manifest PackageManifest
	if err := json.Unmarshal(raw, &manifest); err != nil {
		return fmt.Errorf("decode manifest: %w", err)
	}
	manifest.Files = map[string]string{}
	var paths []string
	err = filepath.WalkDir(root, func(path string, entry os.DirEntry, walkErr error) error {
		if walkErr != nil {
			return walkErr
		}
		if entry.IsDir() || path == filepath.Join(root, "manifest.json") {
			return nil
		}
		relative, err := filepath.Rel(root, path)
		if err != nil {
			return err
		}
		relative = filepath.ToSlash(relative)
		data, err := os.ReadFile(path)
		if err != nil {
			return err
		}
		sum := sha256.Sum256(data)
		manifest.Files[relative] = hex.EncodeToString(sum[:])
		paths = append(paths, relative)
		return nil
	})
	if err != nil {
		return fmt.Errorf("hash package: %w", err)
	}
	sort.Strings(paths)
	manifest.Checksum = checksumManifest(manifest)
	encoded, err := json.Marshal(manifest)
	if err != nil {
		return err
	}
	signature := ed25519.Sign(privateKey, encoded)

	if err := os.MkdirAll(filepath.Dir(output), 0o755); err != nil {
		return err
	}
	file, err := os.Create(output)
	if err != nil {
		return err
	}
	defer file.Close()
	archive := zip.NewWriter(file)
	for name, data := range map[string][]byte{
		"manifest.json": encoded,
		"manifest.sig":  signature,
	} {
		entry, err := archive.Create(name)
		if err != nil {
			return err
		}
		if _, err := entry.Write(data); err != nil {
			return err
		}
	}
	for _, relative := range paths {
		entry, err := archive.Create("files/" + relative)
		if err != nil {
			return err
		}
		data, err := os.ReadFile(filepath.Join(root, filepath.FromSlash(relative)))
		if err != nil {
			return err
		}
		if _, err := entry.Write(data); err != nil {
			return err
		}
	}
	return archive.Close()
}

// VerifyPackage validates the signature and every embedded file hash.
func VerifyPackage(path string, publicKey ed25519.PublicKey) (PackageManifest, error) {
	if len(publicKey) != ed25519.PublicKeySize {
		return PackageManifest{}, errors.New("public key must be ed25519")
	}
	reader, err := zip.OpenReader(path)
	if err != nil {
		return PackageManifest{}, err
	}
	defer reader.Close()
	var manifestBytes, signature []byte
	for _, entry := range reader.File {
		switch entry.Name {
		case "manifest.json":
			manifestBytes, err = readZipEntry(entry)
		case "manifest.sig":
			signature, err = readZipEntry(entry)
		}
		if err != nil {
			return PackageManifest{}, err
		}
	}
	if len(manifestBytes) == 0 || len(signature) == 0 {
		return PackageManifest{}, ErrInvalidPackage
	}
	if !ed25519.Verify(publicKey, manifestBytes, signature) {
		return PackageManifest{}, ErrBadSignature
	}
	var manifest PackageManifest
	if err := json.Unmarshal(manifestBytes, &manifest); err != nil {
		return PackageManifest{}, err
	}
	if manifest.Checksum != checksumManifest(manifest) {
		return PackageManifest{}, ErrInvalidPackage
	}
	for _, entry := range reader.File {
		if !strings.HasPrefix(entry.Name, "files/") {
			continue
		}
		relative := strings.TrimPrefix(entry.Name, "files/")
		expected, ok := manifest.Files[relative]
		if !ok {
			return PackageManifest{}, ErrInvalidPackage
		}
		data, err := readZipEntry(entry)
		if err != nil {
			return PackageManifest{}, err
		}
		sum := sha256.Sum256(data)
		if hex.EncodeToString(sum[:]) != expected {
			return PackageManifest{}, ErrInvalidPackage
		}
	}
	return manifest, nil
}

func checksumManifest(manifest PackageManifest) string {
	encoded, _ := json.Marshal(manifest.Files)
	sum := sha256.Sum256(encoded)
	return hex.EncodeToString(sum[:])
}

func readZipEntry(entry *zip.File) ([]byte, error) {
	reader, err := entry.Open()
	if err != nil {
		return nil, err
	}
	defer reader.Close()
	return io.ReadAll(reader)
}
