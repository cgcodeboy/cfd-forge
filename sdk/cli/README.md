# cfd-forge CLI

Thin CLI over the local control plane. It uses the Python client in
`sdk/python` and has no third-party dependencies.

```bash
python3 sdk/cli/cfdforge.py health
python3 sdk/cli/cfdforge.py simulations
python3 sdk/cli/cfdforge.py create-simulation wing_new
python3 sdk/cli/cfdforge.py submit <simulation-id> --max-iterations 300
python3 sdk/cli/cfdforge.py jobs
python3 sdk/cli/cfdforge.py pause <job-id>
python3 sdk/cli/cfdforge.py plugins
```

Environment overrides:

```bash
CFD_API_URL=http://127.0.0.1:8787 CFD_TENANT=t-aero python3 sdk/cli/cfdforge.py health
```
