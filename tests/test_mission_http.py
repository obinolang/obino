import http.client
import socket
import subprocess
import tempfile
import time
import urllib.error
import urllib.request
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
SERVER_SOURCE = ROOT / "examples" / "mission_server.obn"
CLIENT_SOURCE = ROOT / "examples" / "mission_client.obn"
PORT = 18081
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
    raise FileNotFoundError("Build Obino first with `python build.py`.")


def assert_port_available():
    with socket.socket() as listener:
        try:
            listener.bind(("127.0.0.1", PORT))
        except OSError as error:
            raise RuntimeError(f"Port {PORT} is unavailable.") from error


def request(method, path, body=None):
    data = body.encode("utf-8") if body is not None else None
    req = urllib.request.Request(BASE_URL + path, data=data, method=method)
    try:
        with urllib.request.urlopen(req, timeout=3) as response:
            return response.status, response.read().decode("utf-8")
    except urllib.error.HTTPError as response:
        return response.code, response.read().decode("utf-8")


def compile_program(compiler, source, output):
    result = subprocess.run(
        [str(compiler), str(source), "-o", str(output)],
        cwd=ROOT,
        capture_output=True,
        text=True,
    )
    if result.returncode:
        raise RuntimeError(f"Could not compile {source.name}:\n{result.stdout}{result.stderr}")


def wait_for_server(process, log):
    deadline = time.monotonic() + 10
    while time.monotonic() < deadline:
        if process.poll() is not None:
            log.flush()
            log.seek(0)
            raise RuntimeError("Mission server exited early:\n" + log.read())
        try:
            status, body = request("GET", "/status")
            if status == 200 and "STARLING //" in body:
                return
        except (OSError, urllib.error.URLError, http.client.HTTPException):
            time.sleep(0.1)
    raise TimeoutError("Mission server did not start within 10 seconds.")


def main():
    assert_port_available()
    compiler = find_compiler()
    with tempfile.TemporaryDirectory(prefix="obino-mission-", dir=ROOT / "build") as directory:
        temp = Path(directory)
        suffix = ".exe" if compiler.suffix == ".exe" else ""
        server_exe = temp / ("mission_server" + suffix)
        client_exe = temp / ("mission_client" + suffix)
        compile_program(compiler, SERVER_SOURCE, server_exe)
        compile_program(compiler, CLIENT_SOURCE, client_exe)

        with tempfile.TemporaryFile(mode="w+t", encoding="utf-8") as server_log:
            server = subprocess.Popen(
                [str(server_exe)],
                cwd=ROOT,
                stdout=server_log,
                stderr=subprocess.STDOUT,
            )
            try:
                wait_for_server(server, server_log)
                code, status = request("GET", "/status")
                assert code == 200 and status.startswith("STARLING // SIGNAL SEARCHING")
                _, fuel = request("GET", "/fuel")
                assert fuel == "80"
                print("PASS server starts with shared mission state")

                code, result = request("POST", "/action", "launch")
                assert code == 200 and "LAUNCH BLOCKED" in result
                print("PASS launch requires three scans")

                for scan in range(3):
                    code, result = request("POST", "/action", "scan")
                    assert code == 200 and ("Scan" in result or "SIGNAL ACQUIRED" in result)
                code, status = request("GET", "/status")
                assert status.startswith("STARLING // SIGNAL LOCKED")
                _, scans = request("GET", "/scans")
                assert scans == "3"
                print("PASS scans update shared signal state")

                request("POST", "/action", "mine")
                code, result = request("POST", "/action", "mine")
                assert code == 200 and "3 crystals" in result
                code, result = request("POST", "/action", "evade")
                assert code == 200 and "Solar debris" in result
                code, result = request("POST", "/action", "repair")
                assert code == 200 and "Repair complete" in result
                code, status = request("GET", "/status")
                _, crystals = request("GET", "/crystals")
                _, fuel = request("GET", "/fuel")
                _, hull = request("GET", "/hull")
                assert crystals == "1" and fuel == "35" and hull == "95"
                print("PASS mining, evade, and repair update shared resources")

                code, result = request("POST", "/action", "launch")
                assert code == 200 and "MISSION COMPLETE" in result
                print("PASS launch completes the mission")

                request("POST", "/action", "reset")
                client = subprocess.run(
                    [str(client_exe)],
                    input=BASE_URL + "/\nscan\nquit\n",
                    capture_output=True,
                    text=True,
                    timeout=10,
                    cwd=ROOT,
                )
                assert client.returncode == 0, client.stdout + client.stderr
                assert "MISSION: STARLING //" in client.stdout
                assert "Scan complete" in client.stdout
                code, scans = request("GET", "/scans")
                assert code == 200 and scans == "1"
                print("PASS Obino client sends a command and sees shared state")
            finally:
                server.terminate()
                try:
                    server.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    server.kill()
                    server.wait()


if __name__ == "__main__":
    main()
