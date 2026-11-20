import http.client
import socket
import subprocess
import tempfile
import time
import urllib.error
import urllib.request
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "examples" / "http_server.obn"
PORT = 18080
BASE_URL = f"http://127.0.0.1:{PORT}"


def find_compiler():
    candidates = [
        ROOT / "dist" / "Release" / "obino.exe",
        ROOT / "dist" / "Release" / "obino",
        ROOT / "dist" / "Debug" / "obino.exe",
        ROOT / "dist" / "Debug" / "obino",
    ]
    for candidate in candidates:
        if candidate.is_file():
            return candidate
    raise FileNotFoundError(
        "Obino compiler not found. Build it first with `python build.py`."
    )


def ensure_port_available():
    with socket.socket() as listener:
        try:
            listener.bind(("127.0.0.1", PORT))
        except OSError as error:
            raise RuntimeError(
                f"Port {PORT} is unavailable; stop the process using it and retry."
            ) from error


def request(method, path, body=None):
    data = body.encode("utf-8") if body is not None else None
    req = urllib.request.Request(BASE_URL + path, data=data, method=method)
    try:
        with urllib.request.urlopen(req, timeout=3) as response:
            return response.status, response.read().decode("utf-8")
    except urllib.error.HTTPError as response:
        return response.code, response.read().decode("utf-8")


def wait_until_ready(process, output_log):
    deadline = time.monotonic() + 10
    while time.monotonic() < deadline:
        if process.poll() is not None:
            output_log.flush()
            output_log.seek(0)
            raise RuntimeError(
                "HTTP server exited before becoming ready:\n" + output_log.read()
            )
        try:
            status, body = request("GET", "/health")
            if status == 200 and body == "OK":
                return
        except (OSError, urllib.error.URLError, http.client.HTTPException):
            time.sleep(0.1)
    raise TimeoutError("HTTP server did not become ready within 10 seconds.")


def main():
    ensure_port_available()
    compiler = find_compiler()
    with tempfile.TemporaryDirectory(prefix="obino-http-test-") as directory:
        executable = Path(directory) / ("http_server.exe" if compiler.suffix == ".exe" else "http_server")
        build = subprocess.run(
            [str(compiler), str(SOURCE), "-o", str(executable)],
            cwd=ROOT,
            capture_output=True,
            text=True,
        )
        if build.returncode != 0:
            raise RuntimeError("Could not compile HTTP server:\n" + build.stdout + build.stderr)

        with tempfile.TemporaryFile(mode="w+t", encoding="utf-8") as output_log:
            process = subprocess.Popen(
                [str(executable)],
                cwd=ROOT,
                stdout=output_log,
                stderr=subprocess.STDOUT,
            )
            try:
                wait_until_ready(process, output_log)

                status, body = request("GET", "/hello")
                assert (status, body) == (200, "Hello from Obino"), (status, body)
                print("PASS GET /hello")

                status, body = request("POST", "/echo", "obino-body")
                assert (status, body) == (200, "POST /echo: obino-body"), (status, body)
                print("PASS POST /echo")

                status, body = request("PUT", "/hello")
                assert status == 405, (status, body)
                print("PASS unsupported method returns 405")
            finally:
                process.terminate()
                try:
                    process.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    process.kill()
                    process.wait()


if __name__ == "__main__":
    main()
