"""Small standard-library client for the cfd-forge REST API."""

from __future__ import annotations

import json
import urllib.error
import urllib.request
from typing import Any


class APIError(Exception):
    """An error returned by the control plane."""

    def __init__(self, status: int, code: str, message: str) -> None:
        super().__init__(message)
        self.status = status
        self.code = code
        self.message = message


class Client:
    """Client for one cfd-forge control plane."""

    def __init__(self, base_url: str = "http://127.0.0.1:8787", tenant: str = "t-aero") -> None:
        self.base_url = base_url.rstrip("/")
        self.tenant = tenant

    def _request(self, method: str, path: str, payload: dict[str, Any] | None = None) -> Any:
        data = None if payload is None else json.dumps(payload).encode("utf-8")
        request = urllib.request.Request(
            f"{self.base_url}/api/v1{path}",
            data=data,
            method=method,
            headers={"Content-Type": "application/json", "X-Tenant-ID": self.tenant},
        )
        try:
            with urllib.request.urlopen(request, timeout=15) as response:
                if response.status == 204:
                    return None
                return json.loads(response.read().decode("utf-8"))
        except urllib.error.HTTPError as error:
            body = error.read().decode("utf-8")
            try:
                detail = json.loads(body)["error"]
                raise APIError(error.code, detail.get("code", "E_UNKNOWN"), detail.get("message", body)) from error
            except (KeyError, ValueError, json.JSONDecodeError):
                raise APIError(error.code, "E_UNKNOWN", body or str(error)) from error

    def health(self) -> dict[str, Any]:
        with urllib.request.urlopen(f"{self.base_url}/healthz", timeout=5) as response:
            return json.loads(response.read().decode("utf-8"))

    def list_simulations(self) -> list[dict[str, Any]]:
        return self._request("GET", "/simulations")

    def create_simulation(self, name: str, pack: str = "外流气动", mesh: str = "2.4M hex", cores: int = 512, backend: str = "CPU") -> dict[str, Any]:
        return self._request("POST", "/simulations", {"name": name, "pack": pack, "mesh": mesh, "cores": cores, "backend": backend})

    def get_simulation(self, simulation_id: str) -> dict[str, Any]:
        return self._request("GET", f"/simulations/{simulation_id}")

    def delete_simulation(self, simulation_id: str) -> None:
        self._request("DELETE", f"/simulations/{simulation_id}")

    def submit_job(self, simulation_id: str, max_iterations: int = 300) -> dict[str, Any]:
        return self._request("POST", f"/simulations/{simulation_id}/jobs", {"max_iterations": max_iterations})

    def list_jobs(self, status: str | None = None, limit: int = 100) -> list[dict[str, Any]]:
        query = f"?limit={limit}"
        if status:
            query += f"&status={status}"
        return self._request("GET", f"/jobs{query}")

    def get_job(self, job_id: str) -> dict[str, Any]:
        return self._request("GET", f"/jobs/{job_id}")

    def pause_job(self, job_id: str) -> dict[str, Any]:
        return self._request("POST", f"/jobs/{job_id}/pause")

    def resume_job(self, job_id: str) -> dict[str, Any]:
        return self._request("POST", f"/jobs/{job_id}/resume")

    def cancel_job(self, job_id: str) -> dict[str, Any]:
        return self._request("POST", f"/jobs/{job_id}/cancel")

    def restart_job(self, job_id: str) -> dict[str, Any]:
        return self._request("POST", f"/jobs/{job_id}/restart")

    def list_plugins(self) -> list[dict[str, Any]]:
        return self._request("GET", "/plugins")

    def install_plugin(self, **metadata: Any) -> dict[str, Any]:
        return self._request("POST", "/plugins", metadata)

    def enable_plugin(self, plugin_id: str) -> dict[str, Any]:
        return self._request("POST", f"/plugins/{plugin_id}/enable")

    def disable_plugin(self, plugin_id: str) -> dict[str, Any]:
        return self._request("POST", f"/plugins/{plugin_id}/disable")

    def delete_plugin(self, plugin_id: str) -> None:
        self._request("DELETE", f"/plugins/{plugin_id}")

    def list_parameter_sweeps(self) -> list[dict[str, Any]]:
        return self._request("GET", "/parameter-sweeps")

    def create_parameter_sweep(self, simulation_id: str, name: str, parameter: str, values: list[str]) -> dict[str, Any]:
        return self._request("POST", "/parameter-sweeps", {"simulation_id": simulation_id, "name": name, "parameter": parameter, "values": values})

    def run_parameter_sweep(self, sweep_id: str) -> dict[str, Any]:
        return self._request("POST", f"/parameter-sweeps/{sweep_id}/run")
