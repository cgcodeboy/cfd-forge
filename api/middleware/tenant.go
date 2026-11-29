package middleware

import (
	"context"
	"net/http"

	"github.com/cgcodeboy/cfd-forge/internal/domain/tenant"
)

const tenantKey contextKey = "tenant_id"

// Tenant reads X-Tenant-ID and supplies a default local tenant.
func Tenant(next http.Handler) http.Handler {
	return http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		id := tenant.Normalize(r.Header.Get(tenant.Header))
		ctx := context.WithValue(r.Context(), tenantKey, id)
		next.ServeHTTP(w, r.WithContext(ctx))
	})
}

// TenantFrom returns the tenant selected for the request.
func TenantFrom(ctx context.Context) string {
	id, _ := ctx.Value(tenantKey).(string)
	return tenant.Normalize(id)
}
