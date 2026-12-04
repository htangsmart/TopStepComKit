"""Install the unpublished Buds binary package from an ephemeral loopback HTTP server."""

import functools
import hashlib
import http.server
import json
import os
from pathlib import Path
import subprocess
import tempfile
import threading


DEMO = Path(__file__).resolve().parent
PACKAGE_NAME = "TopStepComKit-Git"
PRODUCT_NAME = "BudsDeviceAIImp"


def package_files(spec, package):
    products = {item["name"]: item for item in spec["subspecs"]}
    selected = set()
    paths = {spec["license"]["file"]}

    def collect(name):
        if name in selected:
            return
        selected.add(name)
        product = products[name]
        for key in ("vendored_frameworks", "vendored_libraries", "preserve_paths", "resources"):
            patterns = product.get(key, [])
            for pattern in [patterns] if isinstance(patterns, str) else patterns:
                matches = sorted(package.glob(pattern))
                if not matches:
                    raise SystemExit(f"Missing binary package files for {name}: {pattern}")
                paths.update(str(path.relative_to(package)) for path in matches)
        for dependency in product.get("dependencies", {}):
            if dependency.startswith(PACKAGE_NAME + "/"):
                collect(dependency.split("/", 1)[1])

    collect(PRODUCT_NAME)
    return sorted(paths)


def install():
    package = Path(os.environ.get("TOPSTEP_BINARY_PACKAGE", DEMO.parents[1])).resolve()
    podspec = package / f"{PACKAGE_NAME}.podspec"
    spec = json.loads(subprocess.check_output(["pod", "ipc", "spec", str(podspec)], text=True))
    paths = package_files(spec, package)
    subprocess.run(["xcodegen", "generate"], cwd=DEMO, check=True)

    with tempfile.TemporaryDirectory(prefix="topstep-buds-package-") as temp:
        archive = Path(temp) / f"{PACKAGE_NAME}.zip"
        subprocess.run(["/usr/bin/zip", "-1qry", str(archive), *paths], cwd=package, check=True)
        digest = hashlib.sha256()
        with archive.open("rb") as stream:
            for chunk in iter(lambda: stream.read(1024 * 1024), b""):
                digest.update(chunk)
        handler = functools.partial(http.server.SimpleHTTPRequestHandler, directory=temp)
        with http.server.ThreadingHTTPServer(("127.0.0.1", 0), handler) as server:
            base = f"http://127.0.0.1:{server.server_port}"
            spec["source"] = {"http": f"{base}/{archive.name}", "sha256": digest.hexdigest()}
            candidate = Path(temp) / f"{PACKAGE_NAME}.podspec.json"
            candidate.write_text(json.dumps(spec), encoding="utf-8")
            thread = threading.Thread(target=server.serve_forever)
            thread.start()
            try:
                environment = dict(os.environ, TOPSTEP_BINARY_PODSPEC_URL=f"{base}/{candidate.name}")
                bypass = environment.get("no_proxy", environment.get("NO_PROXY", ""))
                environment["no_proxy"] = ",".join(filter(None, [bypass, "127.0.0.1"]))
                environment["NO_PROXY"] = environment["no_proxy"]
                subprocess.run(["pod", "install"], cwd=DEMO, env=environment, check=True)
            finally:
                server.shutdown()
                thread.join()
    installed = DEMO / "Pods" / PACKAGE_NAME
    if not (installed / PACKAGE_NAME / "Classes/BudsImp/AI/TopStepBudsKit.xcframework").is_dir():
        raise SystemExit("The installed package is missing the Buds AI binary.")
    source_extensions = {".m", ".mm", ".swift", ".c", ".cpp", ".cc"}
    for item in installed.rglob("*"):
        if item.suffix in source_extensions and item.is_file():
            raise SystemExit(f"Unexpected TopStep implementation source in binary package: {item}")
    print(f"Installed {PACKAGE_NAME}/{PRODUCT_NAME} {spec['version']} from SHA-256 {digest.hexdigest()}")


if __name__ == "__main__":
    install()
