// Package middleware contains HTTP cross-cutting concerns.
package middleware

import (
	"context"
	"net/http"

	"github.com/cgcodeboy/cfd-forge/internal/domain/identity"
)

type contextKey string

const requestIDKey contextKey = "request_id"

// RequestID propagates or creates a request identifier.
func RequestID(next http.Handler) http.Handler {
	return http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		id := r.Header.Get("X-Request-ID")
		if id == "" {
			id = identity.New("req")
		}
		w.Header().Set("X-Request-ID", id)
		ctx := context.WithValue(r.Context(), requestIDKey, id)
		next.ServeHTTP(w, r.WithContext(ctx))
	})
}

// RequestIDFrom returns the current request identifier, if any.
func RequestIDFrom(ctx context.Context) string {
	id, _ := ctx.Value(requestIDKey).(string)
	return id
}
