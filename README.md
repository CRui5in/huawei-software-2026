# 2026 华为软件精英挑战赛仓库说明

## 当前工作约定

- 日常开发只使用 `Linux/` 目录。
- 当前解题语言只使用 C++。
- 算法记录写在根目录的 `SOLUTION.md`。
- 工作规范写在根目录的 `AGENTS.md`。

## 目录说明

- `docx/`：官方题面、编译环境说明、提交说明。
- `Linux/`：官方 Linux 交互器、Runner、practice 数据和 demos，也是当前主工作目录。
- `Win/`：官方 Windows 参考目录，仅用于辅助对照。

## Linux Demo 运行方式

进入 `Linux/` 目录后执行：

```bash
bash run_and_test.sh <solution_file> <input_file> <output_file>
```

参数说明：

1. `solution_file`：待运行的程序文件。
2. `input_file`：输入数据，位于 `data/`，命名格式为 `practice_*.in`。
3. `output_file`：程序输出结果文件。

示例：

```bash
bash run_and_test.sh ./demos/Solution.cpp ./data/practice_1.in ./data/practice_1.out
```

当前推荐把自己的主求解器放在：

```bash
Linux/solution/Solution.cpp
```
