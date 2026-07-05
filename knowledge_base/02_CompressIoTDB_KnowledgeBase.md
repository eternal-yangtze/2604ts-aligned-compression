# Paper Metadata

Title: Improving Time Series Data Compression in Apache IoTDB

Authors: Yuxin Tang, Feng Zhang, Jiawei Guan, Yuan Tian, Xiangdong Huang, Chen Wang, Jianmin Wang, Xiaoyong Du

Year: 2025

Venue / Journal / Conference: PVLDB, Volume 18, Issue 10

DOI (if available): 10.14778/3748191.3748204

Keywords: Homomorphic Compression, Time Series Database, Apache IoTDB, Compressed Query Processing

---

# Problem Definition

论文解决什么问题？
- 传统时序数据库（TSDB）中压缩数据的查询必须先完全解压，导致高延迟和资源消耗。同态压缩（Homomorphic Compression, HC）虽有潜力直接在压缩数据上计算，但尚未被适配到时序数据的复杂特性（高频采样、时间对齐、空值管理等）。

输入是什么？
- 压缩存储的时序数据 chunks（TsFile 格式，采用 lightweight + heavyweight 双重压缩）；SQL 查询（包含 filter、aggregation、expression、group by sliding window、timestamp-based join、slicing 等算子）。

输出是什么？
- 查询结果（以未压缩形式返回给客户端）。

目标优化什么指标？
- 查询吞吐量（throughput，越高越好）；查询延迟（latency，越低越好）；内存使用量（memory usage，越低越好）。

约束条件是什么？
- 必须保持压缩状态下直接计算（不先全量解压）；必须兼容 Apache IoTDB 现有架构；必须支持多种 lightweight 压缩算法（RLE、Dictionary、Ts_2Diff）。

论文假设了哪些前提？
- 时序数据具有高重复率和规律性（适合 RLE 等 light-weight 压缩）；light-weight 压缩贡献了大部分空间节省；general-purpose 压缩（如 LZ4）贡献较小但会造成显著解压开销；IoTDB 采用列式存储（时间列 + 值列分离）；管理员会根据数据特征选择最优压缩策略。

---

# Core Idea

将同态压缩（HC）理论引入时序数据库领域，设计 CompColumn 结构使压缩数据支持直接查询计算，通过 homomorphic operator 映射和 system-level optimizations（late decompression + dynamic auxiliary management）避免全量解压，实现存储压缩与查询高效的双重收益。

---

# Data Structure

## DS1: CompColumn

Name: CompColumn

Purpose: 管理压缩时序数据并提供统一接口供算子直接进行同态计算

Stored Fields:
- `Column[] values`：压缩块数组，每个压缩块为一个 Column
- `int[] compressionOffsetIndex (coIndex)`：压缩偏移索引，双层映射（block-level + fine-grained offsets within block）
- `int hintIndex`：4-byte 整数，记录最后一次访问的 coIndex 位置，用于加速顺序访问

Relationships with Other Structures:
- 继承自 `Column` 抽象类，与 IoTDB 查询层无缝交互
- 通过 `CompColumnBuilder` 构建，通过 `CompColumnEncoder` 进行序列化/反序列化

Update Mechanism:
- 通过 `CompColumnBuilder.writeCompressionBlock()` 写入压缩块
- filter 在 CompColumn 构建阶段下推，过滤掉不满足条件的数据
- `reverse()` 反转数据顺序（ORDER BY TIME DESC）
- 动态辅助编码：在 series scan 阶段动态处理 null bitmap 和 deletion list

Memory Characteristics:
- 平均 20% 内存减少（vs. IoTDB 原始解压后数据）
- 低重复率下可能内存开销增加（RLE 接近原始数据 + CompColumn 额外结构）

## DS2: Compression Offset Index (coIndex)

Name: Compression Offset Index / coIndex

Purpose: 在压缩数据中支持快速定位（避免遍历整个压缩数据集）

Stored Fields:
- Block-level entries：映射未压缩数据块到对应压缩段的起始位置
- Fine-grained offsets within each block：映射具体未压缩 tuple 到压缩块内的相对位置

Relationships with Other Structures: CompColumn 成员

Update Mechanism: 在 CompColumn 构建时初始化；slicing 时增量更新

Memory Characteristics: Not mentioned in paper

## DS3: HintIndex

Name: HintIndex

Purpose: 加速顺序访问，避免每次从头遍历 coIndex

Stored Fields: 4-byte integer（最后访问的 coIndex 位置）

Relationships with Other Structures: CompColumn 成员

Update Mechanism: 顺序访问时，若目标在当前位置之后则从当前位置继续遍历并更新；若在之前则从头开始

Memory Characteristics: 4 bytes

## DS4: Temporary State Accumulators (聚合算子)

Name: Temporary State Accumulators

Purpose: 同态聚合计算时的增量状态变量

Stored Fields (以 variance 为例):
- $m_2$：sum of squared deviations from the mean
- $\bar{v}$：current mean
- $n$：已处理数据点数

Relationships with Other Structures: 聚合算子内部使用

Update Mechanism: 每次接收下一个 data run $(n', v')$ 时增量更新

Memory Characteristics: $O(1)$ per aggregation

---

# Compression Algorithm

## CA1: Run-Length Encoding (RLE)

Algorithm Name: RLE

Input: 时序数据的值列

Output: $(length, value)$ 对序列（run-length 模式）

Compression Type: Repeat-based / Dictionary / Other

Workflow: 将连续重复的值编码为 (重复次数, 值) 对

Time Complexity: $O(n)$

Space Complexity: compressed output

## CA2: Dictionary Encoding

Algorithm Name: Dictionary Encoding

Input: 时序数据的值列（通常为文本数据）

Output: 字典表 + RLE 压缩的索引序列

Compression Type: Dictionary

Workflow: 先建立字符串到整数的字典映射，再将索引序列用 RLE 压缩

Time Complexity: Not mentioned in paper

Space Complexity: Not mentioned in paper

## CA3: Ts_2Diff

Algorithm Name: Ts_2Diff

Input: 时序数据数值列

Output: 基于 delta 的压缩表示

Compression Type: Delta Encoding

Workflow: 存储基值和连续差值序列

Time Complexity: Not mentioned in paper

Space Complexity: Not mentioned in paper

---

# Algorithm Variants

Paper 未明确定义算法变体，但存在以下配置差异：

## Variant 1: Full Homomorphic Query
- Difference from Main Algorithm: 所有算子都通过同态映射直接在压缩数据上计算（RLE 和 Dictionary encoding 所有算子支持）
- Advantages: 零解压开销
- Disadvantages: 仅适用于 RLE 和 Dictionary encoding
- Applicable Scenario: 数据使用 RLE 或 Dictionary 编码

## Variant 2: Partial Homomorphic Query
- Difference from Main Algorithm: 部分算子需要解压（如 Ts_2Diff 不支持 filter/join/group by）
- Advantages: 减少解压开销（延迟解压到必要时）
- Disadvantages: 仍有部分解压
- Applicable Scenario: Ts_2Diff 编码的数据查询

---

# Time-Series Specific Features

Error Bound Type: None（lossless compression）

Error Bound Formula: Not applicable

Streaming Support: Not Supported（设计用于持久化存储数据的查询）

Streaming Mechanism: Not mentioned in paper

Window Size: Query 中通过 `GROUP BY` 指定（如 1m, 1d）

Batch Size: CompColumn 按固定长度子列（如 8,000 点）分片以控制内存

Segment Granularity: Adaptive（基于压缩块（RLE patterns）的自然分段）

Lossless or Lossy: Lossless

Out-of-Order Data Support: Not mentioned in paper

Online Update Support: Supported（lazy deletion 策略：删除列表记录已删除位置而不物理修改）

Concept Drift Handling: Not mentioned in paper

Missing Value Handling:
- Supported
- 对齐数据中 null bitmap 管理：dynamic encoding 将 null runs 合并回压缩数据
- 不对齐数据中：直接遍历 RLE patterns，跳过已删除条目调整 run-length
- 非连续 null：将受影响段回退到原始格式

---

# Query Algorithm

## Query 1: Homomorphic Filter Operator

Algorithm Name: Filter Operator on CompColumn

Input: CompColumn + 过滤条件（unary predicates, binary comparisons, regular expressions）

Output: 过滤后的 CompColumn

Workflow:
1. RLE 编码：扫描 RLE pattern blocks，重复值仅计算一次
2. Dictionary 编码：直接探针字典表，复用结果 bitmap
3. Filter 在 CompColumn 构建阶段下推（push-down），减少构建和传输开销

Time Complexity: $O(R)$ where $R$ is number of RLE runs

Space Complexity: CompColumn output

## Query 2: Homomorphic Aggregation Operator

Algorithm Name: Aggregation on CompColumn

Input: CompColumn + 聚合函数（sum, average, variance, max, min, count）

Output: 标量聚合结果

Workflow:
1. 遍历 CompColumn 的压缩块
2. 对每个 run $(n', v')$ 增量更新临时状态累加器
3. 公式见 Mathematical Formulas
4. Ts_2Diff：block sum = $\Sigma_{i=0}^n ((n-i)d_i)$

Time Complexity: $O(R)$ where $R$ is number of runs

Space Complexity: $O(1)$ temporary accumulators

## Query 3: Homomorphic Join Operator (Algorithm 1)

Algorithm Name: Homomorphic Join with RLE-Encoding

Input: `blocks` (data block array), `rows` (selected join-row index list)

Output: `resultBuilder` (builders for output columns)

Workflow:
1. For each column, initialize output buffers and load compressed data
2. For RLE columns: process each run by identifying overlapping row ranges; constant runs → write uniform values directly; non-constant runs → extract values sequentially
3. For uncompressed columns: use standard row-wise join

Time Complexity: $O(R \cdot C)$（ideal），where $R$ = number of RLE runs, $C$ = columns (traditional: $O(N \cdot C)$, $N$ = selected rows)，当 $R \ll N$ 时显著优于传统方法

Space Complexity: $O(C)$ output columns

## Query 4: Group by Sliding Window

Algorithm Name: Group by Sliding Window on CompColumn

Input: CompColumn + time window specification

Output: 分组后的子 CompColumn

Workflow: 基于时间窗口将数据列以压缩格式切分为小 chunks，在每个 chunk 上直接进行同态聚合计算

Time Complexity: 取决于窗口数和每个窗口内的 runs 数

Space Complexity: 每个窗口的 chunk size

## Query 5: Slicing Operator

Algorithm Name: Slicing on CompColumn

Input: CompColumn + offset + limit

Output: 切分后的子 CompColumn

Workflow:
1. 使用 HintIndex 快速定位 startOffset 和 endOffset
2. 提取对应 values 子数组
3. 增量更新 compressionOffsetIndex

Time Complexity: $O(1)$（via HintIndex）

Space Complexity: 子 CompColumn

## Query 6: Expression Operator

Algorithm Name: Expression on CompColumn

Input: CompColumn + 表达式（arithmetic, logical, comparison）

Output: 变换后的 CompColumn

Workflow:
- RLE：遍历 patterns，每个重复值计算一次
- Dictionary：遍历字典表，不修改实际数据序列
- Ts_2Diff：加减法仅在 base values 上操作，避免遍历所有数据点

Time Complexity: $O(R)$ where $R$ is number of runs

Space Complexity: CompColumn output

---

# Query Capability Matrix

Point Query: Supported（通过 Slicing Operator）

Range Query: Supported（通过 time filter push-down + Slicing）

Aggregation Query: Supported（sum, average, variance, max, min, count）

Similarity Search: Not mentioned in paper

Whole Sequence Matching: Not mentioned in paper

Subsequence Matching: Supported（via Slicing with offset/limit）

kNN Query: Not mentioned in paper

Top-k Query: Not mentioned in paper

Online Query: Supported（IoTDB 在线查询架构）

Streaming Query: Not Supported

Average Complexity: 取决于压缩率——压缩率越高（重复率越高），性能越好

Worst-case Complexity: $O(n)$（零重复率下退化为原始数据扫描）

---

# Index Structure

Index Name: Compression Offset Index (coIndex)

Purpose: 在压缩数据中支持随机访问，避免遍历整个压缩数据集

Node Structure: 两层映射：
- Tier 1: block-level entries（未压缩块起始位置 → 压缩段起始位置）
- Tier 2: fine-grained offsets within each block（tuple → 压缩块内相对位置）

Stored Metadata: 每个压缩块的起始偏移量

Insertion Procedure: CompColumn 构建时，对每个 pattern block 计算起始偏移量

Deletion Procedure: 支持 lazy deletion（deletion list 记录已删除位置）

Update Procedure: slicing 时增量更新 coIndex

Search Procedure:
1. 通过 coIndex 定位目标段
2. 在目标段内进行 narrow-scope search
3. 使用 HintIndex 加速顺序访问

Complexity Analysis:
- Random access: 需要 coIndex 遍历 + 段内搜索
- Sequential access with HintIndex: $O(1)$
- HintIndex 命中率实验证明在大多数情况下命中正确段
- HintIndex 带来 11.7% 平均吞吐量提升

Memory Layout: CompColumn 内的 int 数组 + HintIndex（4 bytes）

---

# Mathematical Formulas

## Formula 1: HC Mapping Definition

LaTeX:
$$\varphi: S_u \rightarrow S_c, \quad \varphi^{-1}(op'(c_1,...,c_n)) = op(\varphi^{-1}(c_1),...,\varphi^{-1}(c_n))$$

Meaning: 同态压缩 $\varphi$ 的定义——在压缩数据上的操作结果解压后应等于先解压再操作的结果

Variables:
- $S_u$：uncompressed time series space
- $S_c$：compressed time series space
- $\varphi$：compression mapping
- $op \in \Pi$：uncompressed operator
- $op' \in \Theta$：compressed operator

Where Used: Section 3.1, HC definition

## Formula 2: Compression Algorithm Composition

LaTeX:
$$\varphi = T_k \circ T_{k-1} \circ ... \circ T_1, \quad T_j \in C = \{T_{delta}, T_{repeat}, T_{pack}, T_{dic}\}$$

Meaning: 时序压缩算法分解为四种基本编码变换的组合（delta, repeat, bit-packing, dictionary）

Variables:
- $C$：基本编码变换集合
- $T_{delta}$：delta encoding transform
- $T_{repeat}$：repeat encoding transform
- $T_{pack}$：bit-packing transform
- $T_{dic}$：dictionary encoding transform

Where Used: Section 3.1

## Formula 3: Traditional Query Process

LaTeX:
$$I_u(c) = (Q_u \circ R_u \circ U)(c) = Q_u(R_u(U(c)))$$

Meaning: 传统压缩查询的三步流程——解压（U）→ 辅助结构恢复（R_u）→ 查询执行（Q_u）

Variables:
- $U$：decompression process
- $R_u$：auxiliary restoration on uncompressed data
- $Q_u$：query on uncompressed data
- $c \in S_c$：compressed time series

Where Used: Section 3.1

## Formula 4: Homomorphic Query Definition (Definition 3.1)

LaTeX:
$$\varphi^{-1}((Q_c \circ R_c)(c_1,...,c_n)) = (Q_u \circ R_u)(\varphi^{-1}(c_1),...,\varphi^{-1}(c_n))$$

Meaning: 同态查询 $Q_c$ 的定义——压缩数据上的查询+恢复结果解压后等于先解压再恢复+查询的结果

Variables:
- $Q_c = \langle op'_1,...,op'_n \rangle$：homomorphic query on compressed data
- $R_c$：auxiliary restoration on compressed data
- $c_1,...,c_n \in S_c$：compressed time series inputs

Where Used: Section 3.1

## Formula 5: Effective Homomorphic Query Condition (Definition 3.4)

LaTeX:
$$Cost(Q_c(c)) < Cost(Q_u(u)), \quad \text{where } c = \varphi(u)$$

Meaning: 有效同态查询——压缩数据上的查询开销必须小于未压缩数据上的开销

Variables:
- $Cost(\cdot)$：operation cost function
- $u \in S_u$：uncompressed time series
- $c$：corresponding compressed data

Where Used: Section 3.2

## Formula 6: Lemma 3.5 - Data Size Monotonicity

LaTeX:
$$Size(u_0) \geq Size(u_1) \geq ... \geq Size(u_{n-1}) \geq Size(u_n)$$

Meaning: 查询操作序列中数据大小单调递减（filter/slicing 减少数据量，aggregation 归约为标量，expression 保持大小，join 重叠合并）

Variables:
- $u_i$：第 $i$ 步操作后的中间结果
- $Size(u)$：time series $u$ 的字节大小

Where Used: Section 3.2, Lemma 3.5

## Formula 7: Proposition 3.6 Cost Inequality

LaTeX:
$$Cost(I_u(c)) \geq Cost(I_c(c))$$

where

$$I_u(c) = (Q_u \circ R_u \circ U)(c), \quad I_c(c) = (I'_u \circ Q_c \circ R_c)(c)$$

Meaning: 有效同态查询的总体开销不大于传统查询——三大因子：解压、辅助恢复、算子计算

Where Used: Section 3.2, Proposition 3.6

## Formula 8: Variance Incremental Update

LaTeX:
$$m_2 \leftarrow m_2 + n' \times (v')^2 - \bar{v}^2 \times \frac{n \times n'}{n + n'}, \quad \bar{v} \leftarrow \frac{n \times \bar{v} + n' \times v'}{n + n'}, \quad n \leftarrow n + n'$$

Meaning: RLE-encoded 数据上的同态方差增量计算公式——使用 run $(n', v')$ 更新累积状态

Variables:
- $m_2$：sum of squared deviations from the mean
- $\bar{v}$：current mean
- $n$：已处理数据点数
- $n'$：当前 run 的 length
- $v'$：当前 run 的 value

Where Used: Section 4.3.1, Figure 4

## Formula 9: Variance Final Value

LaTeX:
$$variance = \frac{m_2}{n}$$

Meaning: 从累积状态 $m_2$ 推导最终方差

Where Used: Section 4.3.1

## Formula 10: Max/Min Incremental Update

LaTeX:
$$tmp_{max} = \max(v', tmp_{max}), \quad tmp_{min} = \min(v', tmp_{min})$$

Meaning: RLE-encoded 同态 max/min 更新

Where Used: Section 4.3.1, Figure 4

## Formula 11: Sum/Average Incremental Update

LaTeX:
$$sum \leftarrow sum + n' \times v', \quad average = \frac{sum}{n}$$

Meaning: RLE-encoded 同态 sum/average 更新

Where Used: Section 4.3.1, Figure 4

## Formula 12: Ts_2Diff Block Sum

LaTeX:
$$\sum_{i=0}^{n} ((n-i)d_i)$$

Meaning: Ts_2Diff 编码数据的 block sum 计算

Variables:
- $n$：block size
- $d_i$：第 $i$ 个 delta value

Where Used: Section 4.3.1

## Formula 13: Compression Ratio (CPR)

LaTeX:
$$CPR = 1 - \frac{\text{size of compressed data}}{\text{size of uncompressed data}}$$

Meaning: 压缩率（越高越好）

Where Used: Section 5.2.2

---

# Pseudocode

**Memory State 定义：** 算法执行过程中需要长期保持的持久化状态变量（如缓冲区、哈希表、游标等）。

**统一状态空间定义（六篇论文通用）：**
- **IDLE**：未初始化状态
- **READY**：已初始化/已加载，等待数据或查询
- **BUILDING**：正在构建/训练中
- **BUFFERING**：正在积累/缓存数据中
- **PROCESSING**：正在处理/计算中
- **UPDATING**：正在更新内部状态
- **DONE**：操作完成，结果就绪
- **ERROR**：异常状态

## Algorithm 1: Homomorphic Join with RLE-Encoding

Purpose: 在 RLE 编码的压缩数据上执行 timestamp-based join

Input:
- `blocks`：data block array of type Column[]
- `rows`：selected join-row index list of type int[]

Output: `resultBuilder`：builders for output columns

Memory State:
| 持久化状态变量 | 类型 | 状态 |
|---|---|---|
| `resultBuilder`：输出列构建器 | CompColumnBuilder | BUILDING → DONE |
| `CompColumn`：当前列的压缩表示 | CompColumn | PROCESSING |
| `subset`：run 内选中的行子集 | Set[int] | PROCESSING |

Procedure:
```
for each column index j in blocks do
    builder := resultBuilder.get(j)
    CompColumn := blocks.getColumn(j)
    if CompColumn is RLE then
        for each run r in CompColumn do
            subset := { k in rows | k in r.range }
            if r represents a single repeated value then
                for each seq in subset do
                    builder.writePattern(seq = null_seq ? null : r.value, |seq|)
            else
                vals := [ r.getValue(k - r.start) or null | k in subset ]
                builder.writePattern(vals, |subset|)
    else
        // Traditional join
return resultBuilder
```

Time Complexity: $O(R \cdot C)$（ideal），传统方法 $O(N \cdot C)$

Space Complexity: $O(C)$

---

# Experimental Setup

Hardware:
- CPU: Intel(R) Core(TM) i9-9900K CPU @ 3.60GHz
- Memory: 64 GB RAM
- Disk: Not mentioned in paper
- GPU: Not mentioned in paper
- Network: Not mentioned in paper

Software:
- Operating System: Not mentioned in paper
- Compiler: Not mentioned in paper
- Programming Language: Java（Apache IoTDB 原生语言）
- Library: Apache IoTDB, TsFile

Parameters:

| 参数名称 | 默认值 | 参数含义 |
|---|---|---|
| Light-weight compression algorithms | RLE (numerical), Dictionary (string), Ts_2Diff (numerical) | 轻量压缩算法选择 |
| Heavyweight compression | LZ4 | 通用压缩算法 |
| Sub-column chunk size | 8,000 points | 内存管理分片大小 |
| Query warm-up rounds | 50 | 系统预热查询轮数 |
| Measured rounds | 150 | 性能测量查询轮数 |
| IoT-benchmark repetition rate range | 0 to 1 | 合成数据重复率范围 |
| IoT-benchmark data values | mean = $1 \times 10^4$ | 合成数据均值 |
| Sensors per device | 5 | 每设备传感器数 |
| Data type | FLOAT | 数据类型 |
| Timeout threshold | 60s | 查询超时阈值 |
| Series length range (scalability) | $10^5$ to $10^9$ | 可扩展性测试 |
| Selectivity range | 0.1% to 90% | 时间范围查询选择性 |
| Real-world datasets | 5 | 真实数据集数量 |
| Synthetic datasets | IoT-benchmark（不同长度和重复率） | 合成数据集 |

Parameter Tuning Range: Not mentioned in paper（IoT-benchmark 参数详述见 Appendix B）

Random Seed: Not mentioned in paper

Run Count: 200 rounds per query（50 warm-up + 150 measurement）

Warm-up Count: 50 rounds

Evaluation Protocol:
- 每个查询执行 200 次，前 50 次预热，后 150 次测量平均延迟
- 对比 Uncompressed / IoTDB / CompressIoTDB-NoLate / CompressIoTDB 四种配置
- 10 个真实查询（Q1-Q10）+ 3 个 benchmark 查询（QT1-QT3）

---

# Dataset Characteristics

## Dataset 1: Weather Forecast (WF)
- Dataset Name: Weather Forecast [99]
- Source: Real
- Real or Synthetic: Real
- Number of Records: 910,576
- Time Span: Not mentioned in paper
- Sampling Rate: Not mentioned in paper
- Dimensions: 6 attributes
- Data Type: Mixed (numerical + string)
- Missing Values: Not mentioned in paper
- Noise Characteristics: Not mentioned in paper
- Train/Test Split: Not applicable
- Download Information Mentioned in Paper: Not mentioned in paper

## Dataset 2: AMPds
- Dataset Name: AMPds [60]
- Source: Real (energy monitoring)
- Real or Synthetic: Real
- Number of Records: 10,490,860
- Time Span: Not mentioned in paper
- Sampling Rate: Not mentioned in paper
- Dimensions: 11 attributes
- Data Type: Numerical
- Missing Values: Not mentioned in paper
- Noise Characteristics: Not mentioned in paper
- Train/Test Split: Not applicable
- Download Information Mentioned in Paper: Not mentioned in paper

## Dataset 3: Smart Grid (SG)
- Dataset Name: Smart Grid [46]
- Source: Real
- Real or Synthetic: Real
- Number of Records: 100,000,000
- Time Span: Not mentioned in paper
- Sampling Rate: Not mentioned in paper
- Dimensions: 5 attributes
- Data Type: Numerical
- Missing Values: Not mentioned in paper
- Noise Characteristics: Not mentioned in paper
- Train/Test Split: Not applicable
- Download Information Mentioned in Paper: Not mentioned in paper

## Dataset 4: Linear Road (LR)
- Dataset Name: Linear Road [13]
- Source: Real (traffic monitoring benchmark)
- Real or Synthetic: Real
- Number of Records: 108,437,193
- Time Span: Not mentioned in paper
- Sampling Rate: Not mentioned in paper
- Dimensions: 6 attributes
- Data Type: Numerical
- Missing Values: Not mentioned in paper
- Noise Characteristics: Not mentioned in paper
- Train/Test Split: Not applicable
- Download Information Mentioned in Paper: Not mentioned in paper

## Dataset 5: Computer Monitor (CM)
- Dataset Name: Computer Monitor [62]
- Source: Real
- Real or Synthetic: Real
- Number of Records: 144,370,688
- Time Span: Not mentioned in paper
- Sampling Rate: Not mentioned in paper
- Dimensions: 4 attributes
- Data Type: Numerical
- Missing Values: Not mentioned in paper
- Noise Characteristics: Not mentioned in paper
- Train/Test Split: Not applicable
- Download Information Mentioned in Paper: Not mentioned in paper

## Dataset 6: IoT-benchmark
- Dataset Name: IoT-benchmark [58, 84]
- Source: Synthetic benchmark
- Real or Synthetic: Synthetic
- Number of Records: $10^5$ to $10^9$
- Time Span: Configurable
- Sampling Rate: Configurable
- Dimensions: 5 sensors per device
- Data Type: FLOAT（monotonically non-decreasing）
- Missing Values: No
- Noise Characteristics: Repetition rate configurable (0 to 1); consecutive repeated lengths not correlated with repetition rate
- Train/Test Split: Not applicable
- Download Information Mentioned in Paper: Generate by IoT-benchmark (Appendix B)

---

# Parameter Sensitivity

Most Sensitive Parameter: Repetition Rate（重复率）/ Light-weight Compression Ratio

Reason: 同态查询的性能增益与压缩效率强相关。高重复率 → RLE 高度压缩 → 更多同态计算优化机会；低重复率 → RLE 接近原始数据 → CompColumn 额外开销可能导致性能退化。

Sensitivity Experiment: Yes（Section 5.3.1, Figure 9）

Key Observation:
- 重复率 0.9 时吞吐量提升高达 75.5%（vs. IoTDB）
- 平均 36.9% 提升
- 重复率 0.1 时性能略低于 Uncompressed（但因实际环境中管理员会选择合适压缩策略，此情况罕见）
- 重复率 0.9 时 operator execution 加速 12.1x

---

# Evaluation Metrics

## Metric 1: Latency
- Formula: 端到端查询延迟（milliseconds）
- Meaning: 查询从发出到返回结果的耗时，越低越好
- Optimization Goal: Minimize

## Metric 2: Throughput
- Formula: 单位时间处理的数据点数或查询数
- Meaning: 系统处理能力，越高越好
- Optimization Goal: Maximize

## Metric 3: Compression Ratio (CPR)
- Formula: $CPR = 1 - \frac{\text{compressed size}}{\text{uncompressed size}}$
- Meaning: 存储空间节省比例
- Optimization Goal: Maximize

## Metric 4: Memory Usage
- Formula: CompColumn 驻留内存大小
- Meaning: 查询执行时的内存占用，越低越好
- Optimization Goal: Minimize

## Metric 5: Speedup Ratio
- Formula: $\frac{\text{latency of baseline}}{\text{latency of CompressIoTDB}}$
- Meaning: 相对基线的加速比
- Optimization Goal: Maximize (>1)

---

# Baselines

## Baseline 1: Uncompressed
- Name: Uncompressed
- Reference Paper: N/A（Apache IoTDB 原生不支持的模式）
- Core Idea: 不使用任何压缩，直接存储和查询原始数据
- Advantages: 无解压开销
- Disadvantages: 存储和 I/O 开销大
- Why Chosen: 衡量压缩本身的 tradeoff

## Baseline 2: IoTDB
- Name: IoTDB (Original Apache IoTDB)
- Reference Paper: [9]
- Core Idea: 使用双重压缩（lightweight + LZ4）但查询时需要完全解压
- Advantages: 存储高效，TPCx-IoT benchmark 排名第一
- Disadvantages: 查询时需要全量解压（延迟增加 15.8%）
- Why Chosen: 作为目标系统基线（CompressIoTDB 基于此改进）

## Baseline 3: CompressIoTDB-NoLate
- Name: CompressIoTDB-NoLate
- Reference Paper: This paper（ablation variant）
- Core Idea: CompressIoTDB 但禁用 late decompression 优化
- Advantages: 同态查询 + 动态辅助管理
- Disadvantages: 仍然提前解压 general-purpose compression
- Why Chosen: 隔离 late decompression 的贡献

---

# Innovation Extraction

Existing Limitation:
传统 TSDB 中压缩数据查询需要完全解压，解压开销占查询总时长的 65%（IoTDB），且先解压再查询的范式无法利用压缩结构进行优化计算。现有同态压缩方法仅支持通用文本压缩算法（如 LZW）和基础算子，未能适配时序数据的特殊复杂性（时间对齐、null bitmap、lazy deletion、时间依赖查询等）。

Innovation:
1. 首次将同态压缩理论系统性地引入时序数据库领域，建立形式化模型定义 Homomorphic Query、Direct/Partial/Effective/Ineffective Homomorphic Query
2. 设计 CompColumn 数据结构——压缩时序数据的统一内存表示，通过 compression offset index + HintIndex 实现高效压缩数据访问
3. 实现六种核心时序算子的同态映射（Filter、Aggregation、Expression、Join、Group by Sliding Window、Slicing）
4. 两项 system-level 优化：dynamic auxiliary management（动态处理 null 和 deletion）+ late decompression（延迟通用解压至数据访问时）

Technical Effect:
- 平均 53.4% 吞吐量提升（vs. IoTDB），20.0% 内存减少
- 延迟降低 33.1%（vs. IoTDB），20.3%（vs. Uncompressed）
- 同态算子执行加速 5.5x 平均（最高 12.1x at 0.9 repetition）
- Chunk reader 加速 20.8x（vs. Uncompressed）、4.4x（vs. IoTDB）
- Ts_2Diff 聚合查询延迟降低 43.2%

Applicable Scenario:
- 高重复率时序数据（IoT 传感器、工业监控）的存储和查询
- 需要高压缩率同时维持低查询延迟的 TSDB 场景
- 与 Apache IoTDB 原生集成

Potential Patent Keywords:
- Homomorphic Compression for Time Series / 时序数据同态压缩
- CompColumn Data Structure / 压缩列数据结构
- Homomorphic Query Operator / 同态查询算子
- Late Decompression / 延迟解压
- Dynamic Auxiliary Management / 动态辅助结构管理
- Compression Offset Index / 压缩偏移索引

---

# Implementation Hints

Core Modules:
1. Data Structure Module：CompColumn, coIndex, HintIndex
2. Operator Module：6 个 homomorphic operators
3. Optimization Module：dynamic auxiliary management, late decompression
4. CompColumnBuilder / CompColumnEncoder：序列化/反序列化

External Dependencies: Apache IoTDB, TsFile, LZ4

Implementation Notes:
- CompColumn 继承 Column 抽象类，通过统一接口隐藏压缩算法细节
- Filter 在 CompColumn 构建阶段下推
- 序列化格式依编码算法不同
- 已集成到 Apache TsFile 存储层

Known Difficulties:
- 低重复率下 RLE 效果差，CompColumn 额外结构导致内存增加
- delta-based 算法（Ts_2Diff）对 filter/join/group by 支持有限
- 非连续 null 需要 revert 压缩段到原始格式
- 对齐/不对齐数据的 null 处理策略不同

Edge Cases:
- 极端低选择性（0.1%）查询：late decompression 效果最显著（42.9% latency reduction vs. IoTDB）
- 数据集长度 $10^9$：IoTDB 在 QT2/QT3 全量查询超时（60s），CompressIoTDB 仍然可用
- 不对齐数据 join：产生 null 值需动态编码
- Lazy deletion：需在遍历时跳过 deleted 条目调整 run-length

Memory Considerations:
- CompColumn 平均 20% 内存减少
- 低重复率（0.1）下内存可能增加（CPR=1.27）
- 高重复率（0.9）下内存显著减少（CPR=0.32）

---

# Mapping to C++ Components

Suggested Classes:
- `CompColumn`：压缩列核心类
- `CompColumnBuilder`：CompColumn 构建器
- `CompColumnEncoder`：CompColumn 序列化/反序列化器
- `CompressionOffsetIndex`：压缩偏移索引
- `HomomorphicOperator`：同态算子基类
- `HomomorphicFilter`、`HomomorphicAggregation`、...：具体算子
- `AuxiliaryManager`：动态辅助结构管理器
- `LateDecompressor`：延迟解压管理器

Suggested Structs:
- `CompressionBlock`：$\{values, startOffset\}$ 压缩块
- `RLEPattern`：$\{length, value\}$ RLE 模式
- `AggState`：$\{m_2, \bar{v}, n\}$ 聚合状态
- `HintIndex`：$\{lastPosition\}$ 提示索引

Suggested Enums:
- `EncodingType`：$\{RLE, DICT, TS2DIFF, DELTA, PACK, ...\}$
- `OperatorType`：$\{FILTER, JOIN, AGGREGATION, GROUP_BY, EXPRESSION, SLICING\}$

Suggested Interfaces:
- `ICompColumn`：CompColumn 接口（getObject, getRegion, subColumn, reverse, getEncoding）
- `IHomomorphicOperator`：同态算子接口
- `ICompressionCodec`：压缩编码接口

Suggested Modules:
- `comp_column`：CompColumn 数据结构模块
- `homomorphic_ops`：同态算子实现模块
- `aux_manager`：辅助结构管理模块
- `late_decomp`：延迟解压模块

---

# Reproduction Difficulty

Difficulty: Medium

Reason: 需要在 Apache IoTDB 内部进行深度改造（Java 代码库），理论框架清晰但实现涉及数据库内核修改；合成数据需使用 IoT-benchmark 生成

Main Bottlenecks:
- Apache IoTDB 源码理解和修改（数据流、查询引擎、存储层）
- CompColumn 与现有 Column 抽象类的正确集成
- 六种算子的完整同态实现（特别是 Join 和 Group by Sliding Window）
- Late decompression 在 TsFile 层的集成
- Dynamic auxiliary management（null + deletion）的正确性保证

Missing Details in Paper:
- 操作系统和编译器版本
- 各数据集的详细统计（时间跨度、采样率、噪声特征、缺失值情况）
- IoT-benchmark 数据生成的具体算法参数（在 Appendix B 中，但此处未给出）
- Java 具体实现细节（仅给出伪代码）
- LZ4 以外的 heavyweight compression 选项
- Random seed 和详细的参数搜索范围

---

# One Sentence Summary

CompressIoTDB 首次将同态压缩理论引入时序数据库，通过 CompColumn 数据结构和系统级优化（late decompression + dynamic auxiliary management）使 Apache IoTDB 能在压缩数据上直接执行完整的 SQL 查询算子链，实现平均 53.4% 吞吐量提升和 20% 内存节省。

---

# Extraction Quality Checklist

- [x] 所有公式已提取（13 formulas）
- [x] 所有算法已提取（Algorithm 1 + 6 query operators）
- [x] 所有数据结构已提取（4 data structures）
- [x] 所有实验参数已提取
- [x] 所有 Baseline 已提取（3 baselines）
- [x] 所有评价指标已提取（5 metrics）
- [x] 所有时序特征已提取
- [x] 所有索引结构已提取（coIndex + HintIndex）
- [x] 未使用论文外推测
