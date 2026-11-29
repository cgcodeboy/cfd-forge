# cfd-forge Python client

Standard-library client for the local control plane. No third-party packages.

```python
from cfdforge import Client

client = Client("http://127.0.0.1:8787", tenant="t-aero")
simulation = client.create_simulation("wing_new")
job = client.submit_job(simulation["id"], max_iterations=300)
print(client.get_job(job["id"]))
```

Install for local use:

```bash
pip install -e sdk/python
```

The client covers simulations, jobs, plugins and parameter sweeps through the
same public REST API used by the browser workbench and CLI.
