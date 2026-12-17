# SQLite 3.54.1 大整数与 REAL 混排优化

本实验针对混合排序中的 8 字节整数，减少首键比较时的通用解包开销。两种混合排序在 6 轮测试中均快于原版。

[实验报告 PDF](SorterLab/SQLite排序优化实验报告.pdf) · [Word 版](SorterLab/SQLite排序优化实验报告.docx) · [补丁](SorterLab/numeric.patch) · [原始数据](SorterLab/results.csv) · [测试程序](SorterLab/bench.c)

## 优化原理

[原提案](https://sqlite.org/bugs/info/08ea6cef24e95eff16eda16b754e09828ba4e69212dc920361df72518d8ab12a)利用首键类型选择比较器。本仓库使用的 SQLite 3.54.1 已有 REAL 比较器。这里保留原有 typeMask 和分派逻辑，仅替换 vdbeSorterCompareRealInt 中任一首键为序列类型 6 时的通用回退。

| 首键组合 | 处理 |
|---|---|
| 8 字节整数与整数 | 复用 vdbeSorterCompareInt，含后续键与降序处理 |
| 8 字节整数与 REAL | 直接解码首字段，调用 sqlite3IntFloatCompare，整数在右侧时取反 |
| 其余组合 | 保持原有路径 |

例如 9007199254740993 比 9007199254740992.0 大，先转换为 double 会把两者误判为相等。混合比较返回零时，若还有排序键就调用 vdbeSorterCompareTail。只有首键比较结果受首键 DESC 影响。算法仍为原排序算法，无新增逐行存储。收益取决于原先触发通用回退的比较次数。可用无类型列保留两种存储类型，已有索引直接提供顺序时没有这项收益。

## 本机验证

Windows，Zig 0.13.0 cc -O2 -DNDEBUG，固定种子 42。无索引，每组 40 万行，六轮交替执行。统计从开始执行到取完行的墙钟时间，包括行号哈希。每列时间独立取中位数，加速比取每轮原版时间除以补丁版时间的中位数。

| 场景 | 原版 ms | 补丁 ms | 加速比 |
|---|---:|---:|---:|
| MEMORY 混合升序 |356.896|316.687|1.131×|
| MEMORY REAL |270.688|261.847|1.019×|
| MEMORY INTEGER |261.067|256.461|1.016×|
| FILE 混合降序，rowid 升序 |295.948|234.528|1.264×|

混合组交替绑定整数与 double，数值范围约为 ±2^53，绝大多数整数需要 8 字节。FILE 组设置 cache_size=-512，未测量实际磁盘写入。两组的排序方向和键数不同，不能据此推断存储方式的影响。对照组的微小差异可能来自噪声。未测 CPU 周期或 speedtest1。

21 个边界样本按两个方向逐行对照 rowid，覆盖 ±2^53 附近、64 位整数边界、无穷、零及次正规数。大样本对照行数和有序 rowid 的 64 位哈希。所有查询检查 SQLITE_STMTSTATUS_SORT。未运行完整 SQLite 回归套件。

## 复现

在仓库根目录用 PowerShell、Python 3.11 和 Zig 0.13.0 运行以下命令（将 zig 加入 PATH）。脚本从相邻 SQLiteCoverage 读取原版，生成临时构建目录，重写SorterLab 目录中的 numeric.patch 和 results.csv。保留临时编译产物供检查。

~~~powershell
Set-Location SorterLab
.\run.ps1
~~~

numeric.patch 针对合并版 sqlite3.c。移植到独立 src/vdbesort.c 时需要核对对应函数和版本。
