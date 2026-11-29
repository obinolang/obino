import argparse
import hashlib
import platform
import re
import shutil
import subprocess
import sys
import tempfile
import time
import zipfile
from pathlib import Path

BINARY_BASE_NAME = "obino"
RELEASE_NOTES = """Attached are ZIP bundles for macOS (x64 / ARM64 / Universal), Linux (x64 / ARM64), and Windows (x64 / ARM64). Each bundle contains a `.sha256` checksum and a platform archive (`.zip` for Windows or `.tar.gz` for Linux / macOS). The platform archive contains `LICENSE`, `README.md`, the final `bin/obino` executable, and the standard library in `src/std/`.

After installation, extract the platform archive from the main ZIP bundle, place the extracted directory somewhere you will remember, and make its `bin/` and `src/std/` folders part of your PATH environment variable, or the equivalent."""


def run_command(command: list[str]) -> None:
    print(f"-> Running: {' '.join(command)}")
    subprocess.run(command, check=True)


def normalize_arch(machine: str) -> str:
    aliases = {
        "x64": "x86_64",
        "x86_64": "x86_64",
        "amd64": "x86_64",
        "arm64": "arm64",
        "aarch64": "arm64",
        "universal": "universal",
    }
    try:
        return aliases[machine.lower()]
    except KeyError as exc:
        raise argparse.ArgumentTypeError(
            f"Unsupported architecture '{machine}'. Choose x64, arm64, or universal."
        ) from exc


def normalize_version(version: str) -> str:
    if re.fullmatch(
        r"v\d+\.\d+\.\d+(?:-[0-9A-Za-z.-]+|-[αβ])?(?:\+[0-9A-Za-z.-]+)?[αβ]?",
        version,
    ):
        version = version[1:]
    version_body = version[:-1] if version.endswith(("α", "β")) else version
    if (
        len(version) > 64
        or not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9._+-]{0,63}", version_body)
        or version_body.endswith(".")
    ):
        raise argparse.ArgumentTypeError(
            "Version must be 1-64 letters, digits, dots, underscores, plus signs, or hyphens, "
            "optionally ending in Greek alpha or beta."
        )
    return version


def release_tag(version: str) -> str:
    return f"v{version}"


def compute_sha256(file_path: Path) -> str:
    sha256 = hashlib.sha256()
    with open(file_path, "rb") as f:
        for chunk in iter(lambda: f.read(8192), b""):
            sha256.update(chunk)
    return sha256.hexdigest()


def command_output(command: list[str]) -> str:
    result = subprocess.run(command, capture_output=True, text=True)
    if result.returncode:
        detail = result.stderr.strip() or f"Command exited with status {result.returncode}."
        raise RuntimeError(detail)
    return result.stdout.strip()


def github_repository(root_dir: Path) -> str:
    remote = command_output(["git", "-C", str(root_dir), "remote", "get-url", "origin"])
    match = re.fullmatch(
        r"(?:https://github\.com/|ssh://git@github\.com/|git@github\.com:)"
        r"([^/]+)/([^/]+?)(?:\.git)?",
        remote,
    )
    if match is None:
        raise RuntimeError(f"Cannot determine GitHub repository from origin remote: {remote}")
    return f"{match.group(1)}/{match.group(2)}"


def expected_archive_names(version: str) -> set[str]:
    builds = (
        ("windows", "x86_64", "zip"),
        ("windows", "arm64", "zip"),
        ("linux", "x86_64", "gztar"),
        ("linux", "arm64", "gztar"),
        ("macos", "x86_64", "gztar"),
        ("macos", "arm64", "gztar"),
        ("macos", "universal", "gztar"),
    )
    extensions = {"zip": ".zip", "gztar": ".tar.gz"}
    return {
        f"{BINARY_BASE_NAME}-v{version}-{os_label}-{arch}{extensions[archive_format]}"
        for os_label, arch, archive_format in builds
    }


def create_release_bundles(dist_dir: Path, archive_names: set[str]) -> list[Path]:
    assets_dir = dist_dir / "release-assets"
    assets_dir.mkdir(parents=True, exist_ok=True)
    bundles = []
    for archive_name in sorted(archive_names):
        archive = dist_dir / archive_name
        checksum = dist_dir / f"{archive_name}.sha256"
        bundle_base = archive_name.removesuffix(".tar.gz").removesuffix(".zip")
        bundle = assets_dir / f"{bundle_base}-bundle.zip"
        with zipfile.ZipFile(bundle, "w", compression=zipfile.ZIP_DEFLATED) as output:
            output.write(archive, archive.name)
            output.write(checksum, checksum.name)
        bundles.append(bundle)
    return bundles


def publish_github_release(
    root_dir: Path,
    version: str,
    branch: str,
    assets: list[Path],
    description: str,
    overwrite: bool,
) -> None:
    gh = shutil.which("gh")
    if gh is None:
        raise RuntimeError("Publishing the release requires GitHub CLI ('gh').")
    repository = github_repository(root_dir)
    tag = release_tag(version)
    description = description.strip()
    notes = f"{description}\n\n{RELEASE_NOTES}" if description else RELEASE_NOTES
    if overwrite:
        existing_release = subprocess.run(
            [gh, "release", "view", tag, "--repo", repository],
            capture_output=True,
            text=True,
        )
        if existing_release.returncode == 0:
            run_command([
                gh,
                "release",
                "upload",
                tag,
                *(str(asset) for asset in assets),
                "--clobber",
                "--repo",
                repository,
            ])
            run_command([
                gh,
                "release",
                "edit",
                tag,
                "--title",
                f"Obino {tag}",
                "--notes",
                notes,
                "--repo",
                repository,
            ])
            return
        detail = f"{existing_release.stdout}\n{existing_release.stderr}".lower()
        if "release not found" not in detail and "http 404" not in detail:
            raise RuntimeError(
                existing_release.stderr.strip()
                or existing_release.stdout.strip()
                or f"Could not check whether GitHub release {tag} exists."
            )

    run_command([
        gh,
        "release",
        "create",
        tag,
        *(str(asset) for asset in assets),
        "--repo",
        repository,
        "--target",
        branch,
        "--title",
        f"Obino {tag}",
        "--notes",
        notes,
    ])


def dispatch_all_platform_builds(
    root_dir: Path,
    dist_dir: Path,
    version: str,
    clean: bool,
    description: str,
    overwrite: bool,
) -> None:
    gh = shutil.which("gh")
    if gh is None:
        raise RuntimeError(
            "Building every platform requires GitHub CLI ('gh') authenticated for this repository."
        )
    command_output([gh, "auth", "status", "--hostname", "github.com"])
    repository = github_repository(root_dir)
    branch = command_output(["git", "-C", str(root_dir), "branch", "--show-current"])
    if not branch:
        raise RuntimeError("Cannot dispatch a build while HEAD is detached; check out a branch first.")

    gh_repo_args = ["--repo", repository]
    workflow_filter = [
        gh,
        "run",
        "list",
        "--workflow",
        "release.yml",
        "--branch",
        branch,
        "--event",
        "workflow_dispatch",
        "--limit",
        "20",
        "--json",
        "databaseId",
        "--jq",
        ".[].databaseId",
        *gh_repo_args,
    ]
    previous_runs = set(filter(None, command_output(workflow_filter).splitlines()))
    run_command([
        gh,
        "workflow",
        "run",
        "release.yml",
        "--ref",
        branch,
        "--field",
        f"version={version}",
        *gh_repo_args,
    ])

    run_id = None
    deadline = time.monotonic() + 120
    while time.monotonic() < deadline:
        run_ids = command_output(workflow_filter).splitlines()
        run_id = next((candidate for candidate in run_ids if candidate not in previous_runs), None)
        if run_id is not None:
            break
        time.sleep(3)
    if run_id is None:
        raise RuntimeError("Timed out waiting for the GitHub Actions package workflow to start.")

    run_command([gh, "run", "watch", run_id, "--exit-status", *gh_repo_args])
    expected_names = expected_archive_names(version)
    with tempfile.TemporaryDirectory(prefix="obino-packages-") as download_dir:
        run_command([
            gh,
            "run",
            "download",
            run_id,
            "--dir",
            download_dir,
            *gh_repo_args,
        ])
        downloaded_files = {
            path.name: path
            for path in Path(download_dir).rglob("*")
            if path.is_file()
        }
        for archive_name in sorted(expected_names):
            archive = downloaded_files.get(archive_name)
            checksum_file = downloaded_files.get(f"{archive_name}.sha256")
            if archive is None or checksum_file is None:
                raise RuntimeError(f"Missing package or checksum from CI: {archive_name}")
            checksum_fields = checksum_file.read_text(encoding="utf-8").split()
            if (
                len(checksum_fields) != 2
                or checksum_fields[1] != archive_name
                or checksum_fields[0] != compute_sha256(archive)
            ):
                raise RuntimeError(f"Checksum verification failed for {archive_name}")

        if clean:
            shutil.rmtree(dist_dir, ignore_errors=True)
        dist_dir.mkdir(parents=True, exist_ok=True)
        for archive_name in sorted(expected_names):
            shutil.copy2(downloaded_files[archive_name], dist_dir / archive_name)
            shutil.copy2(downloaded_files[f"{archive_name}.sha256"], dist_dir / f"{archive_name}.sha256")

    bundles = create_release_bundles(dist_dir, expected_names)
    publish_github_release(root_dir, version, branch, bundles, description, overwrite)
    print(f"\nAll platform packages downloaded to: {dist_dir}")


def find_compiled_binary(build_dir: Path, exe_name: str) -> Path:
    candidates = [
        build_dir / exe_name,
        build_dir / "Release" / exe_name,
        build_dir / "bin" / exe_name,
        build_dir / "bin" / "Release" / exe_name,
        build_dir.parent / "dist" / exe_name,
        build_dir.parent / "dist" / "Release" / exe_name,
    ]
    for candidate in candidates:
        if candidate.is_file():
            return candidate
    raise FileNotFoundError(
        f"Could not find compiled binary '{exe_name}' in the expected build outputs "
        f"under {build_dir} or {build_dir.parent / 'dist'}"
    )


def main() -> None:
    parser = argparse.ArgumentParser(description="Build and package production binaries.")
    parser.add_argument(
        "--version",
        type=normalize_version,
        default="0.1.0",
        help="Package version (for example, 0.0.0-alpha, 0.0.0-beta, or 1.2.3; Greek suffixes also supported)",
    )
    parser.add_argument(
        "--desc",
        default="",
        help="Custom description displayed at the top of the GitHub release notes",
    )
    parser.add_argument(
        "--overwrite",
        action="store_true",
        help="Replace assets and update notes when the GitHub release version already exists",
    )
    parser.add_argument(
        "--arch",
        type=normalize_arch,
        default=None,
        help="Target architecture: x64, arm64, or universal (macOS only)",
    )
    parser.add_argument("--clean", action="store_true", help="Wipe build/ and dist/ before building")
    parser.add_argument(
        "--local",
        action="store_true",
        help="Build only for the current host instead of dispatching all platform builds",
    )
    args = parser.parse_args()
    root_dir = Path(__file__).resolve().parent
    build_dir = root_dir / "build"
    dist_dir = root_dir / "dist"
    std_src_dir = root_dir / "src" / "std"
    if not args.local:
        if args.arch is not None:
            parser.error("--arch can only be used with --local; the default builds all platforms.")
        try:
            dispatch_all_platform_builds(
                root_dir, dist_dir, args.version, args.clean, args.desc, args.overwrite
            )
        except (RuntimeError, subprocess.CalledProcessError) as exc:
            parser.error(str(exc))
        return
    if args.overwrite:
        parser.error("--overwrite can only be used when publishing all platform builds.")

    current_os = platform.system()
    os_settings = {
        "Windows": ("windows", f"{BINARY_BASE_NAME}.exe", {"x86_64", "arm64"}),
        "Darwin": ("macos", BINARY_BASE_NAME, {"x86_64", "arm64", "universal"}),
        "Linux": ("linux", BINARY_BASE_NAME, {"x86_64", "arm64"}),
    }
    if current_os not in os_settings:
        parser.error(f"Unsupported operating system: {current_os}")
    os_label, exe_name, supported_arches = os_settings[current_os]
    try:
        target_arch = normalize_arch(args.arch or platform.machine())
    except argparse.ArgumentTypeError as exc:
        parser.error(str(exc))
    if target_arch not in supported_arches:
        parser.error(f"Architecture '{target_arch}' is not supported on {os_label}.")
    if current_os == "Linux" and target_arch != normalize_arch(platform.machine()):
        parser.error("Linux packaging currently supports only the host architecture.")
    if not std_src_dir.is_dir():
        print(f"Error: Standard library directory not found at {std_src_dir}", file=sys.stderr)
        sys.exit(1)
    strip = None
    if current_os in ("Linux", "Darwin"):
        strip = shutil.which("strip")
        if strip is None:
            parser.error("The 'strip' utility is required to produce a release package.")
    if args.clean:
        shutil.rmtree(build_dir, ignore_errors=True)
        shutil.rmtree(dist_dir, ignore_errors=True)
    dist_dir.mkdir(parents=True, exist_ok=True)

    if current_os == "Windows":
        cmake_arch = "ARM64" if target_arch == "arm64" else "x64"
        run_command(["cmake", "-S", str(root_dir), "-B", str(build_dir), "-A", cmake_arch])
        run_command(["cmake", "--build", str(build_dir), "--config", "Release", "--parallel"])
    elif current_os == "Darwin":
        cmake_args = [
            "cmake",
            "-S",
            str(root_dir),
            "-B",
            str(build_dir),
            "-DCMAKE_BUILD_TYPE=Release",
        ]
        if target_arch == "universal":
            cmake_args.append("-DCMAKE_OSX_ARCHITECTURES=x86_64;arm64")
        elif target_arch == "arm64":
            cmake_args.append("-DCMAKE_OSX_ARCHITECTURES=arm64")
        elif target_arch == "x86_64":
            cmake_args.append("-DCMAKE_OSX_ARCHITECTURES=x86_64")
        run_command(cmake_args)
        run_command(["cmake", "--build", str(build_dir), "--parallel"])
    elif current_os == "Linux":
        run_command([
            "cmake",
            "-S",
            str(root_dir),
            "-B",
            str(build_dir),
            "-DCMAKE_BUILD_TYPE=Release",
        ])
        run_command(["cmake", "--build", str(build_dir), "--parallel"])

    binary_path = find_compiled_binary(build_dir, exe_name)
    if strip is not None:
        strip_cmd = ["strip", "-x", str(binary_path)] if current_os == "Darwin" else ["strip", str(binary_path)]
        strip_cmd[0] = strip
        run_command(strip_cmd)

    pkg_name = f"{BINARY_BASE_NAME}-v{args.version}-{os_label}-{target_arch}"
    stage_dir = dist_dir / pkg_name
    if stage_dir.exists():
        shutil.rmtree(stage_dir)
    try:
        (stage_dir / "bin").mkdir(parents=True)
        shutil.copy2(binary_path, stage_dir / "bin" / exe_name)
        shutil.copytree(std_src_dir, stage_dir / "src" / "std")
        for extra_file in ("LICENSE", "README.md"):
            src_extra = root_dir / extra_file
            if src_extra.is_file():
                shutil.copy2(src_extra, stage_dir / extra_file)
        archive_format = "zip" if current_os == "Windows" else "gztar"
        archive_path = Path(
            shutil.make_archive(
                base_name=str(dist_dir / pkg_name),
                format=archive_format,
                root_dir=str(dist_dir),
                base_dir=pkg_name,
            )
        )
    finally:
        shutil.rmtree(stage_dir, ignore_errors=True)

    checksum = compute_sha256(archive_path)
    checksum_file = Path(f"{archive_path}.sha256")
    checksum_file.write_text(f"{checksum}  {archive_path.name}\n", encoding="utf-8")
    print("\nBuild complete!")
    print(f"Archive:  {archive_path}")
    print(f"Checksum: {checksum_file}")


if __name__ == "__main__":
    main()