# EGP

项目使用 mcpp 构建，依赖由 vcpkg 安装。

原 CMake 子项目分别对应 `common`、`core`、`engine/graphics/VulkanRenderer`、
`engine/graphics/window`、`engine/graphics`、`engine`、`ui` 和 `app` 这些 mcpp
workspace 成员。`mcpp/vcpkg` 是共享的 vcpkg 适配成员，负责安装依赖并向图形库提供
头文件和链接信息。

安装 mcpp 和 vcpkg 后设置 `VCPKG_ROOT`。首次构建或更新依赖时，先运行 vcpkg 适配成员，
让依赖在编译依赖它们的成员之前安装完成；之后构建应用：

```sh
mcpp build -p egp-vcpkg
mcpp build -p egp-app
```

在 workspace 根目录运行 `mcpp build` 会构建全部成员；首次全量构建前也应先运行
`mcpp build -p egp-vcpkg`。vcpkg 安装在 `target/vcpkg`，由 mcpp 动作执行。当前按
`MCPP_TARGET` 映射：

| mcpp target | vcpkg triplet |
| --- | --- |
| `x86_64-linux-gnu` | `x64-linux` |
| `x86_64-windows-gnu` | `x64-mingw-dynamic` |
| `x86_64-windows-msvc` | `x64-windows` |

`MCPP_TARGET` 选择的是目标 ABI，不是编译器可执行文件。vcpkg 仍按 triplet 规则选择
依赖编译器：Windows MSVC ABI 需要 Visual Studio 工具集和 SDK，MinGW ABI 需要 MinGW GCC
可用。

Linux 原生目标使用当前系统 sysroot；SFML 的静态链接还需要主机提供 X11、OpenGL 和
udev 开发库。
