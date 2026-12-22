"""Shared MARS CLI setup: no writes to the user's Java/MARS preferences."""
import os
from pathlib import Path
import shutil
import subprocess


def resolve_java(java, javac=None):
    executable = shutil.which(str(java))
    if not executable:
        raise ValueError(f"Java executable not found: {java}")
    java_path = Path(executable).absolute()
    if javac:
        compiler = shutil.which(str(javac))
    else:
        sibling = java_path.with_name("javac.exe" if os.name == "nt" else "javac")
        compiler = str(sibling) if sibling.is_file() else shutil.which("javac")
    if not compiler:
        raise ValueError("isolated MARS tests require a JDK (javac), not a JRE; specify --javac")
    return str(java_path), str(Path(compiler).absolute())


def prepare_mars(java, jar, directory, javac=None):
    """Compile the small preference adapter once, then return the MARS command prefix."""
    java, javac = resolve_java(java, javac)
    jar = Path(jar).resolve()
    if not jar.is_file():
        raise ValueError(f"MARS jar not found: {jar}")
    directory = Path(directory).resolve()
    directory.mkdir(parents=True, exist_ok=True)
    source = Path(__file__).resolve().parent / "support" / "MarsPreferencesFactory.java"
    result = subprocess.run([javac, "-encoding", "UTF-8", "-d", str(directory), str(source)],
                            capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=30)
    if result.returncode:
        raise ValueError(f"failed to compile MARS preferences adapter: {result.stderr}")
    return [java, "-Djava.util.prefs.PreferencesFactory=MarsPreferencesFactory",
            "-cp", os.pathsep.join((str(directory), str(jar))), "Mars"]
