# Paper Metadata

Title: Piecewise Linear Approximation of Streaming Time Series Data with Max-error Guarantees

Authors: Ge Luo, Ke Yi, Siu-Wing Cheng, Zhenguo Li, Wei Fan, Cheng He, Yadong Mu

Year: 2015

Venue / Journal / Conference: IEEE 31st International Conference on Data Engineering (ICDE 2015)

DOI (if available): 978-1-4799-7964-6/15

Keywords: Piecewise Linear Approximation, Streaming Time Series, Max-error Guarantee, Online Algorithm, Mixed-type PLA

---

# Problem Definition

论文解决什么问题？
- 现有 PLA 算法只优化 segment 数量（要么全是 disjoint segments，要么全是 continuous PLA），但都不真正最小化表示大小（参数数量）。本论文提出 mixed-type PLA（可混合使用 joint/disjoint knots），真正最小化表示大小。

输入是什么？
- 流式时间序列 $S = ((x_1, y_1), (x_2, y_2), ..., (x_n, y_n))$，$x_1 < x_2 < ... < x_n$；预设误差界 $\varepsilon$

输出是什么？
- 混合型分段线性函数 $f$（mixed-type PLA），满足 $\forall i: |f(x_i) - y_i| \leq \varepsilon$

目标优化什么指标？
- $size(f) = 2 \times \#\text{joint knots} + 3 \times \#\text{disjoint knots}$（最小化表示大小）

约束条件是什么？
- 在线算法（数据逐个到达、事先不知道 $n$）；$O(1)$ amortized 处理时间 per record；小工作空间

论文假设了哪些前提？
- $x$ 坐标（timestamp）始终为正（允许用正负号区分 knot 类型）；数据按时间顺序到达；异常值已在预处理中移除

---

# Core Idea

将 PLA 问题转化为 extended polygon 中的 fitting 问题，通过 visible region / closing window 的几何性质建立 C[k]（右most reachable window）的递推关系，用动态规划 + 剪枝 + early-output 实现在线最优 mixed-type PLA。

---

# Data Structure

## DS1: Extended Polygon $P$

Name: Extended Polygon $P$

Purpose: 将 PLA 拟合问题转化为几何约束——任何满足 $\varepsilon$ 误差的 PLA 必须完全位于 $P$ 内

Stored Fields:
- Upper chain $U$：从 $p_1^u$ 到 $p_n^u$ 的上边界（$p_i^u = (x_i, y_i + \varepsilon)$）
- Lower chain $L$：从 $p_1^l$ 到 $p_n^l$ 的下边界（$p_i^l = (x_i, y_i - \varepsilon)$）
- Initial window：$p_1^u p_1^l$
- Final window：$p_n^u p_n^l$

Relationships with Other Structures: Visible region 和 closing window 相对于 $P$ 定义

Update Mechanism: 在线构建——每段仅依赖连续 3 个点（$l_i(x)$ 和 $u_i(x)$ 的定义）

Memory Characteristics: 旧数据部分可丢弃，仅需维护活动区域的凸包

## DS2: Window $w$

Name: Window $w$

Purpose: $P$ 内的一个垂直段，一端在 $U$ 上，一端在 $L$ 上

Stored Fields: $(w^u, w^l)$——上端点、下端点

Relationships with Other Structures: 定义偏序 $\preceq$（right side 关系）

Update Mechanism: 通过 closing window 计算派生新 window

Memory Characteristics: 每个 window 存储 2 个点

## DS3: Visible Region $vr(w)$

Name: Visible Region $vr(w)$

Purpose: window $w$ 右侧能直接"看到"的区域（即从 $w$ 上某点发出一条不离开 $P$ 的射线能到达的点集）

Stored Fields:
- 凸包（$U$ 的下凸包 + $L$ 的上凸包）
- 两条支撑线 $z^+, z^-$（最大/最小斜率的分离线）
- 四个切点 $l^+, r^+, l^-, r^-$

Relationships with Other Structures: $vr(w)$ 的右边界为 $cw(w)$（closing window）

Update Mechanism: 每个新数据点到达时更新凸包和支撑线

Memory Characteristics: 凸包大小在最坏情况下 $O(n)$，实际中基本为常数

## DS4: Closing Window $cw(w)$

Name: Closing Window $cw(w)$

Purpose: $vr(w)$ 的右边界——从 $w$ 出发的单线段能到达的最远 window

Stored Fields: $(cw^u, cw^l)$

Relationships with Other Structures: $C[k]$（右most reachable window）通过 $cw(\cdot)$ 和 $nw(\cdot)$ 递归定义

Update Mechanism: 当新数据点使 $z^-$ 或 $z^+$ 与凸包相交时，$vr(w)$ 关闭（closed），$cw(w)$ 生成

Memory Characteristics: 每个 closing window 存储 2 个点

## DS5: Next Window $nw(w)$

Name: Next Window $nw(w)$

Purpose: window $w$ 右侧紧邻的由数据点定义的 window（$p_i^u p_i^l$）

Stored Fields: $(p_i^u, p_i^l)$

Relationships with Other Structures: 在 disjoint knot 场景中使用

Update Mechanism: 随数据到达自然确定

Memory Characteristics: 2 个点

## DS6: DP Arrays ($C[\cdot], pred[\cdot], ref[\cdot]$)

Name: DP 数组

Purpose: 动态规划状态——$C[k]$ 为 size=$k$ 的 PLA 能到达的最右 window

Stored Fields:
- $C[k]$：当前 window
- $pred[k]$：前驱指针（$k-2$ 或 $k-3$）
- $ref[k]$：$C[k]$ 被指向的引用计数

Relationships with Other Structures: $lvr$（open visible regions list）维护最多 5 个活跃的 $vr$

Update Mechanism: 每关闭一个 $vr$ 就计算新的 $C[k]$；PRUNE 删除 $ref=0$ 的条目；EARLY-OUTPUT 输出尾部确定部分

Memory Characteristics: 实际中非尾部仅 3-4 个条目，最坏情况 $O(n)$

---

# Compression Algorithm

Algorithm Name: Mixed-type PLA

Input: 流式时间序列 $S$，误差 $\varepsilon$

Output: mixed-type PLA $f$

Compression Type: PLA / Piecewise Approximation

Workflow: 转化为 extended polygon $\rightarrow$ 计算 visible regions $\rightarrow$ DP 计算 $C[k]$ $\rightarrow$ 剪枝 + 提前输出

Time Complexity: $O(1)$ amortized per data point

Space Complexity: $O(1)$ 实际（最坏 $O(n)$，有下界证明表明不可避免）

---

# Algorithm Variants

Paper 对比了四种算法作为 baselines，未定义自身变体：
- Swing filter（heuristic disjoint PLA，非最优）
- Slide filter（optimal disjoint PLA）
- Cont-PLA（optimal continuous PLA）
- Mixed-PLA（本文 optimal mixed-type PLA）

---

# Time-Series Specific Features

Error Bound Type: Absolute（$l_\infty$-error / max-error）

Error Bound Formula: $|f(x_i) - y_i| \leq \varepsilon$ for all $i$

Streaming Support: Supported（在线算法——数据逐个到达即输出）

Streaming Mechanism: 基于 early-output 技术，DP 前缀确定后立即输出

Window Size: Not applicable（segment 自适应长度）

Batch Size: Not applicable（逐点处理）

Segment Granularity: Adaptive（mixed-type——每个 knot 可为 joint 或 disjoint）

Lossless or Lossy: Lossy（但受 $\varepsilon$ max-error 约束）

Out-of-Order Data Support: Not Supported

Handling Strategy: Not mentioned in paper

Online Update Support: Supported（核心设计目标——online streaming algorithm）

Concept Drift Handling: Not mentioned in paper

Missing Value Handling: Not mentioned in paper（假设异常值预处理中已移除）

---

# Query Algorithm

Not mentioned in paper（PLA 压缩算法，非查询算法）

---

# Query Capability Matrix

Not applicable（该论文聚焦于压缩表示生成，不涉及查询处理）

---

# Index Structure

Not mentioned in paper（不涉及索引结构）

---

# Mathematical Formulas

## Formula 1: PLA Representation Size

LaTeX:
$$size(f) = 2 \times (\#\text{joint knots}) + 3 \times (\#\text{disjoint knots})$$

Meaning: mixed-type PLA 的表示大小——joint knot 需要 2 个参数 $(x, y)$，disjoint knot 需要 3 个参数 $(x, y, y')$

Where Used: Section I-A

## Formula 2: Disjoint Knot Storage Trick

LaTeX: 将 disjoint knot $(x, y, y')$ 存储为 $(-x, y, y')$

Meaning: 利用 $x$ 坐标总是正的事实，通过符号区分 knot 类型

Where Used: Section I-A

## Formula 3: Extended Polygon Lower Boundary

LaTeX:
$$l_i(x) = \begin{cases} \overleftrightarrow{p_1^l p_2^l}(x) & \text{if } i = 1 \\ \min\{\overleftrightarrow{p_{i-1}^u p_i^l}(x), \overleftrightarrow{p_i^l p_{i+1}^l}(x)\} & \text{if } 2 \leq i \leq n-1 \end{cases}$$

Meaning: extended polygon $P$ 下边界定义——取 $p_{i-1}^u p_i^l$ 线和 $p_i^l p_{i+1}^l$ 线的较小值

Variables:
- $p_i^u = (x_i, y_i + \varepsilon)$
- $p_i^l = (x_i, y_i - \varepsilon)$
- $\overleftrightarrow{pq}(x)$：过 $p,q$ 直线在 $x$ 处的 $y$ 值

Where Used: Section III-A

## Formula 4: Extended Polygon Upper Boundary

LaTeX:
$$u_i(x) = \begin{cases} \overleftrightarrow{p_1^u p_2^u}(x) & \text{if } i = 1 \\ \max\{\overleftrightarrow{p_{i-1}^l p_i^u}(x), \overleftrightarrow{p_i^u p_{i+1}^u}(x)\} & \text{if } 2 \leq i \leq n-1 \end{cases}$$

Meaning: extended polygon $P$ 上边界定义

Where Used: Section III-A

## Formula 5: Rightmost Reachable Window Recurrence ($C[k]$)

LaTeX:
$$C[k] = \begin{cases} cw(w_0) & \text{if } k = 0 \\ cw(nw(C[k-3])) & \text{if } k = 3 \text{ or } (k \geq 5 \text{ and } cw(C[k-2]) \preceq cw(nw(C[k-3]))) \\ cw(C[k-2]) & \text{else} \end{cases}$$

Meaning: 使用 size=$k$ 的 PLA 能到达的最右 window 的递推定义

Variables:
- $w_0$：initial window
- $cw(w)$：window $w$ 的 closing window
- $nw(w)$：window $w$ 的 next window
- $\preceq$：right side 偏序

Where Used: Section III-C

## Formula 6: Learned Index Position Prediction

Not applicable（此论文不涉及 learned index）

## Formula 7: Window Partial Order $\preceq$

LaTeX: $w_1 \preceq w_2$ if $w_2$ is completely on the right side of $w_1$

Meaning: window 间的右偏序关系

Where Used: Section III-B

---

# Pseudocode

**Memory State 定义：** 算法执行过程中需要长期保持的持久化状态变量（如缓冲区、哈希表、游标等）。

**统一状态空间（六篇论文通用）：IDLE / READY / BUILDING / BUFFERING / PROCESSING / UPDATING / DONE / ERROR**

## Algorithm 1: UPDATE(p)

Purpose: 处理一个到达的数据点 $p$，更新所有 open visible regions 和 DP 状态

Input: 新到达的数据点 $p$

Output: 无显式输出（内部更新 DP 表）

Memory State:
| 持久化状态变量 | 类型 | 状态 |
|---|---|---|
| $lvr$：open visible regions list | List[vr] | PROCESSING |
| $C[\cdot]$：rightmost reachable windows | List[Window] | UPDATING |
| $pred[\cdot]$：前驱指针 | List[int] | UPDATING |
| $ref[\cdot]$：引用计数 | List[int] | UPDATING |
| $k$：当前最大 PLA size | int | UPDATING |

Procedure:
```
for each vr in lvr do
    if vr is open then
        vr.update(p)
while vr(nw(C[k-3])), vr(C[k-2]) are both closed do
    if cw(nw(C[k-3])) follows cw(C[k-2]) then
        C[k] := cw(nw(C[k-3]))
        pred[k] := k - 3
        ref[k-3] := ref[k-3] + 1
    else
        C[k] := cw(C[k-2])
        pred[k] := k - 2
        ref[k-2] := ref[k-2] + 1
    discard vr(nw(C[k-3])), vr(C[k-2]) from lvr
    create vr(C[k]), vr(nw(C[k])) and insert them to lvr
    k := k + 1
    PRUNE(C[.], pred[.])
EARLY-OUTPUT(C[.], pred[.])
```

Time Complexity: $O(1)$ amortized per point

Space Complexity: $O(1)$ typical, $O(n)$ worst-case

## Algorithm 2: PRUNE

Purpose: 删除 $ref=0$ 的 DP 条目（不可能成为最优解的部分）

Memory State:
| 持久化状态变量 | 类型 | 状态 |
|---|---|---|
| $i$：当前检查索引 | int | PROCESSING |

Procedure:
```
i := k - 4
while i > 0 and ref[i] = 0 do
    i' := pred[i]
    delete C[i], pred[i], ref[i]
    ref[i'] := ref[i'] - 1
    i := i'
```

Time Complexity: $O(1)$ amortized

## Algorithm 3: EARLY-OUTPUT

Purpose: 当 DP 前缀确定后立即输出 PLA 片段

Memory State:
| 持久化状态变量 | 类型 | 状态 |
|---|---|---|
| $head$：list head pointer | ref | PROCESSING |
| $next$：second entry pointer | ref | PROCESSING |

Procedure:
```
head := the first entry in C[.]
next := the second entry in C[.]
while ref[head] = 1 and ref[next] = 1 do
    if next < k - 3 then
        output the corresponding piece of C[head]
        discard C[head]
        head := next
        next := the next entry after C[next]
```

Time Complexity: $O(1)$ amortized

---

# Experimental Setup

Hardware:
- CPU: 3.00GHz processor
- Memory: 16 GB RAM
- Disk: Not mentioned in paper
- GPU: Not mentioned in paper
- Network: Not mentioned in paper

Software:
- Operating System: Not mentioned in paper
- Compiler: Not mentioned in paper
- Programming Language: Not mentioned in paper
- Library: Not mentioned in paper

Parameters:

| 参数名称 | 默认值 | 参数含义 |
|---|---|---|
| Error $\varepsilon$ | 0.5%, 1%, ..., 5% of data range | $l_\infty$ error bound |
| Data range | $\max - \min$ of dataset | 用于归一化 $\varepsilon$ |

Parameter Tuning Range: $\varepsilon$ 从 0.5% 到 5%（步长 0.5%）扫描

Random Seed: Not mentioned in paper

Run Count: Not mentioned in paper

Warm-up Count: Not mentioned in paper

Evaluation Protocol:
- 对比 4 种算法：Swing filter, Slide filter, Cont-PLA, Mixed-PLA
- 评估 PLA size（以 Slide filter 为 1 归一化）
- 评估时间和空间开销

---

# Dataset Characteristics

## Dataset 1: Sea Surface Temperature
- Dataset Name: Sea Surface Temperature (TAO/PMEL)
- Source: NOAA PMEL (http://www.pmel.noaa.gov/tao)
- Real or Synthetic: Real
- Number of Records: 210,851
- Time Span: Not mentioned in paper（10-minute intervals）
- Sampling Rate: 10 minutes
- Dimensions: 1 (univariate)
- Data Type: Real-valued
- Missing Values: Not mentioned in paper
- Noise Characteristics: Not mentioned in paper
- Train/Test Split: Not applicable
- Download Information Mentioned in Paper: http://www.pmel.noaa.gov/tao

## Datasets 2-9: UCR Time Series Archive
- Dataset Names: Lighting2, Lighting7, Wafer, Cricket-X, Cricket-Y, Cricket-Z, FaceFour, Mote
- Source: UCR Time Series Data Archive (http://www.cs.ucr.edu/~eamonn/time_series_data/)
- Real or Synthetic: Real
- Dimensions: 1 (univariate)
- Other characteristics: Not mentioned in paper（论文仅提及这些数据集在平滑度、平稳性等方面展现不同特征）

---

# Parameter Sensitivity

Most Sensitive Parameter: $\varepsilon$（error bound）

Reason: $\varepsilon$ 直接决定允许的近似误差大小，影响 segment 数量；$\varepsilon$ 越大→PLA size 越小

Sensitivity Experiment: Yes（$\varepsilon$ 在 0.5%–5% data range 变化，Figure 10）

Key Observation:
- Mixed-PLA 在所有 $\varepsilon$ 和所有数据集上均一致优于 Slide filter 和 Cont-PLA（约 15% size reduction）
- Slide filter 和 Cont-PLA 之间无明显胜者

---

# Evaluation Metrics

## Metric 1: PLA Size
- Formula: $size(f) = 2 \times \#\text{joint knots} + 3 \times \#\text{disjoint knots}$
- Meaning: 表示 PLA 所需参数总数，以 Slide filter 为 1 归一化
- Optimization Goal: Minimize

## Metric 2: Update Time per Data Point
- Formula: 平均每数据点处理时间（microseconds）
- Meaning: 在线处理效率
- Optimization Goal: Minimize（目标 $O(1)$）

## Metric 3: Space Usage
- Formula: 最大工作内存（KB）
- Meaning: 在线算法内存开销
- Optimization Goal: Minimize

## Metric 4: Output Delay
- Formula: early-output 技术的延迟（segments 数）
- Meaning: 从数据到达至输出 PLA 片段的滞后
- Optimization Goal: Minimize（实际 3-4 segments）

---

# Baselines

## Baseline 1: Swing Filter
- Name: Swing filter
- Reference Paper: [5] (Elmeleegy et al.)
- Core Idea: 启发式算法生成 suboptimal continuous PLA
- Advantages: 速度快、空间小
- Disadvantages: 非最优（PLA size 最大）
- Why Chosen: 是最早的 continuous PLA 在线算法代表

## Baseline 2: Slide Filter
- Name: Slide filter
- Reference Paper: [4] (O'Rourke, 1981); [5] (Elmeleegy et al. rediscovery)
- Core Idea: 最优 disjoint PLA 在线算法
- Advantages: 最优 disjoint PLA
- Disadvantages: disjoint 格式参数多
- Why Chosen: 最优 disjoint PLA 基线

## Baseline 3: Cont-PLA
- Name: Cont-PLA
- Reference Paper: [6] (Hakimi and Schmeichel)
- Core Idea: 最优 continuous PLA 在线算法
- Advantages: 最优 continuous PLA
- Disadvantages: continuous 约束导致更多 segments
- Why Chosen: 最优 continuous PLA 基线

---

# Innovation Extraction

Existing Limitation:
现有 PLA 算法只最小化 segment 数量（全部 joint knots 或全部 disjoint knots），但 segment 数量不等同于真实表示大小（参数数量）。joint knot 需 2 参数，disjoint knot 需 3 参数。

Innovation:
1. 提出 mixed-type PLA——允许自适应混合使用 joint 和 disjoint knots 真正最小化表示大小
2. 将问题转化为 extended polygon 中的几何 fitting 问题
3. 基于 visible region / closing window 的几何性质建立 $C[k]$ 递推关系（Order-preserving Lemma + Non-crossing Lemma）
4. 动态规划 + 剪枝 + early-output 实现在线最优算法
5. 证明 $\Omega(n)$ 最坏空间下界（对任意 PLA 算法不可避免）

Technical Effect:
- 平均减少 15% 表示大小（vs. Slide filter / Cont-PLA）
- $O(1)$ amortized update time（实测 < 2 μs/data point）
- 小工作空间（实测 ~1KB）
- Early-output 延迟仅 3-4 segments

Applicable Scenario:
- 物联网传感器数据在线压缩
- 有严格 max-error 要求的时序数据流
- 有限缓冲区/带宽的数据采集设备

Potential Patent Keywords:
- Mixed-type Piecewise Linear Approximation / 混合型分段线性近似
- Extended Polygon Fitting / 扩展多边形拟合
- Closing Window / 闭合窗口
- Early-output Dynamic Programming / 提前输出动态规划
- Rightmost Reachable Window / 最右可达窗口

---

# Implementation Hints

Core Modules:
1. Extended polygon 构建器
2. Visible region 计算器（凸包 + 支撑线）
3. DP 引擎（$C[k]$ 递推 + 剪枝 + 提前输出）
4. PLA 重构器

External Dependencies: Not mentioned in paper

Implementation Notes:
- Supporting lines $z^+, z^-$ 用于分离两个凸包
- Each new point arriving: update convex hulls → check if visible region closed → advance DP
- At most 5 concurrent open visible regions ($lvr$)
- Tail output when $ref[head]=ref[next]=1$

Known Difficulties:
- 凸包维护的正确实现
- 支撑线旋转和 crossing point 检测
- 剪枝后引用计数的连锁更新
- 最坏情况下的空间管理

Edge Cases:
- Contrived inputs 可导致 $O(n)$ 空间（下界证明说这是不可避免的）
- $k=1$ 无有效 PLA（size=1 无意义）
- 异常值需预处理移除

Memory Considerations:
- 实际使用 ~1KB
- 最坏情况 $O(n)$（有理论下界）

---

# Mapping to C++ Components

Suggested Classes:
- `ExtendedPolygon`：扩展多边形
- `Window`：窗口
- `VisibleRegion`：可见区域
- `ConvexHull`：凸包
- `MixedPLASolver`：混合型 PLA DP 求解器
- `StreamProcessor`：流处理器

Suggested Structs:
- `Point`：$\{x, y\}$ 点
- `Segment`：$\{start, end\}$ 线段
- `Knot`：$\{type, x, y, y'\}$ knot
- `DPEntry`：$\{C, pred, ref\}$

Suggested Enums:
- `KnotType`：$\{JOINT, DISJOINT\}$

Suggested Interfaces:
- `IPLASolver`：PLA 求解器接口

Suggested Modules:
- `extended_polygon`：扩展多边形模块
- `visible_region`：可见区域计算模块
- `dp_engine`：DP 引擎模块
- `early_output`：提前输出模块

---

# Reproduction Difficulty

Difficulty: Medium

Reason: 算法基于几何概念（凸包、visible region、closing window）需要较强的计算几何背景；DP 递推和剪枝逻辑精细

Main Bottlenecks:
- Visible region 算法的正确实现（凸包更新 + 支撑线维护）
- $C[k]$ 递推的 base cases 处理
- Prune 和 Early-output 的正确性验证
- 凸包数据结构的选择和实现

Missing Details in Paper:
- 编程语言和编译器
- 操作系统
- 凸包数据结构的具体选择
- Base cases $k=0,2,3,4$ 的显式处理伪代码
- UCR 数据集的具体序列长度和统计信息

---

# One Sentence Summary

首次提出 mixed-type PLA 概念，通过 extended polygon 几何建模和动态规划 + 提前输出技术，实现在线最优表示大小（比最优连续/不连续 PLA 减少约 15% 参数）。

---

# Extraction Quality Checklist

- [x] 所有公式已提取（5 formulas）
- [x] 所有算法已提取（Algorithm 1, 2, 3）
- [x] 所有数据结构已提取（6 data structures）
- [x] 所有实验参数已提取
- [x] 所有 Baseline 已提取（3 baselines）
- [x] 所有评价指标已提取（4 metrics）
- [x] 所有时序特征已提取
- [x] 所有索引结构已提取（N/A）
- [x] 未使用论文外推测
