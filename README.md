# 2026 华为软件精英挑战赛仓库说明

## 当前工作约定

- `2026-04-10` 起，当前有效规则以 `docx/` 下的初赛正式赛文档为准。
- 日常开发只使用 `Linux_new/` 目录。
- `Linux/` 保留为练习赛历史工作区与旧可见数据区。
- 当前解题语言只使用 C++。
- 算法记录写在根目录的 `SOLUTION.md`。
- 工作规范写在根目录的 `AGENTS.md`。

## 目录说明

- `docx/`：官方题面、编译环境说明、提交说明。
- `Linux_new/`：正式赛官方 Linux 包，也是当前主工作目录。
- `Linux/`：练习赛官方 Linux 包、旧 `practice` 数据、历史实验与旧求解器归档。
- `Win/`：官方 Windows 参考目录，仅用于辅助对照。
- `Linux_new/solution/344620_old.cpp`：练习赛最高分版本归档，仅供正式赛参考，不是当前候选提交。

## 当前本地运行方式

进入 `Linux_new/` 目录后执行：

```bash
bash run_and_test.sh <solution_file> <input_file> <output_file> <timeout_ms>
```

参数说明：

1. `solution_file`：待运行的程序文件。
2. `input_file`：输入数据文件。当前仓库里旧的可见 `practice` 数据仍在 `../Linux/data/`。
3. `output_file`：程序输出结果文件。
4. `timeout_ms`：本地交互总超时时间，建议与正式赛 `90s` 总时限保持一致。

示例：

```bash
bash run_and_test.sh ./solution/Solution.cpp ../Linux/data/practice_1.in ./solution/practice_1.formal.out 90000
```

当前推荐把自己的主求解器放在：

```bash
Linux_new/solution/Solution.cpp
```

如果需要批量做本地 visible 回归，推荐使用：

```bash
bash visible_overlap_eval.sh ./solution/Solution.cpp visible_eval
```

这条辅助流程只汇报两类信息：

- visible `practice_*.in` 上的重叠判定通过情况；
- 本地预处理和求解时间。

它仍然会借用 `../Linux/data/practice_*.out` 去驱动官方 `Checker`，但这些文件不是正式赛官方参考答案，所以这条流程故意不再输出 `correct score`、`perform score`、`total score`。不要把它当成正式赛线上得分代理。
