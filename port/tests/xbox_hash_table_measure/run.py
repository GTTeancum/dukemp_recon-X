"""Run the same shared passive hash owner observer with actual host allocator."""
import pathlib, subprocess, sys, tempfile, os
root=pathlib.Path(__file__).resolve().parents[3]
compiler=sys.argv[1] if len(sys.argv)>1 else os.environ.get("CXX","clang++")
fixture=pathlib.Path(__file__).with_name("fixture.cpp")
with tempfile.TemporaryDirectory() as tmp:
    for opt in ("0","2"):
        exe=pathlib.Path(tmp)/("fixture-O"+opt)
        subprocess.run([compiler,"-std=c++17","-O"+opt,"-fsanitize=address,undefined","-fno-sanitize-recover=all","-I"+str(root/"port/include"),str(fixture),"-o",str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
