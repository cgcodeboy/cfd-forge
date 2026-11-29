FROM golang:1.24 AS build
WORKDIR /src
COPY go.mod go.sum ./
RUN go mod download
COPY . .
RUN CGO_ENABLED=0 go build -trimpath -ldflags="-s -w" -o /out/cfdforge ./cmd/cfdforge

FROM gcr.io/distroless/static-debian12:nonroot
WORKDIR /app
COPY --from=build /out/cfdforge /app/cfdforge
ENV CFD_ADDR=0.0.0.0:8787
EXPOSE 8787
ENTRYPOINT ["/app/cfdforge"]
