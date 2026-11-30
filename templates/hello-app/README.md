# hello-app 模板

最小窗口应用：240×150、渐变、色板、点击换色、q 退出。

```sh
./build.sh                 # 需要 aarch64-linux-gnu-gcc 和 aster-os 的 libc
# 产出 build/helloapp.elf 与 build/helloapp.asp
```

换成自己的名字：

```sh
NAME=myapp ./build.sh
```

打包规则写在 `tools/pkgtool.py`，格式规范见 `spec/ASPA.md`。
