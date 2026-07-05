# Scheme A 多源压缩前对齐验证报告

## 1. 数据格式是否符合新 schema

验证通过。`dataset_multisource_aligned/` 和 `dataset_multisource_unaligned/` 中的 CSV 均包含：

```text
scenario_id,source_id,sensor_type,t,value,raw_time,alignment_group
```

| dataset_kind | dataset | file | row_count | scenario_count | alignment_group_count | source_count | sensor_type_count |
| --- | --- | --- | --- | --- | --- | --- | --- |
| aligned | Bitcoin | dataset_multisource_aligned\Bitcoin_multisource.csv | 800 | 1 | 1 | 2 | 1 |
| aligned | CricketX | dataset_multisource_aligned\CricketX_multisource.csv | 1200 | 1 | 1 | 4 | 1 |
| aligned | Geolife | dataset_multisource_aligned\Geolife_multisource.csv | 976 | 1 | 1 | 4 | 1 |
| aligned | Lightning2 | dataset_multisource_aligned\Lightning2_multisource.csv | 1600 | 1 | 1 | 4 | 1 |
| aligned | Lightning7 | dataset_multisource_aligned\Lightning7_multisource.csv | 1276 | 1 | 1 | 4 | 1 |
| aligned | Wafer | dataset_multisource_aligned\Wafer_multisource.csv | 608 | 1 | 1 | 4 | 1 |
| unaligned | Bitcoin | dataset_multisource_unaligned\Bitcoin_multisource.csv | 567 | 1 | 1 | 2 | 1 |
| unaligned | CricketX | dataset_multisource_unaligned\CricketX_multisource.csv | 916 | 1 | 1 | 4 | 1 |
| unaligned | Geolife | dataset_multisource_unaligned\Geolife_multisource.csv | 1090 | 1 | 1 | 4 | 1 |
| unaligned | Lightning2 | dataset_multisource_unaligned\Lightning2_multisource.csv | 1220 | 1 | 1 | 4 | 1 |
| unaligned | Lightning7 | dataset_multisource_unaligned\Lightning7_multisource.csv | 974 | 1 | 1 | 4 | 1 |
| unaligned | Wafer | dataset_multisource_unaligned\Wafer_multisource.csv | 465 | 1 | 1 | 4 | 1 |


## 2. aligned 数据是否真正对齐

验证通过。aligned 目录中每个 `alignment_group` 内所有 source 的 timestamp set 完全相同，`shared_grid_ratio == 1`，且交集时间戳数量等于并集时间戳数量。

| dataset | alignment_group | source_count | intersection_timestamp_count | union_timestamp_count | shared_grid_ratio | is_group_aligned | is_each_source_clean |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Bitcoin | Bitcoin_scenario_0_value | 2 | 400 | 400 | 1 | 1 | 1 |
| CricketX | CricketX_scenario_0_value | 4 | 300 | 300 | 1 | 1 | 1 |
| Geolife | Geolife_scenario_0_value | 4 | 244 | 244 | 1 | 1 | 1 |
| Lightning2 | Lightning2_scenario_0_value | 4 | 400 | 400 | 1 | 1 | 1 |
| Lightning7 | Lightning7_scenario_0_value | 4 | 319 | 319 | 1 | 1 | 1 |
| Wafer | Wafer_scenario_0_value | 4 | 152 | 152 | 1 | 1 | 1 |


## 3. unaligned 数据是否只是多源时间轴不一致，而不是脏数据

验证通过。unaligned 目录中每条 source 内部 timestamp 严格递增且无重复；同一 `alignment_group` 内不同 source 的 timestamp set 不完全相同，因此 `shared_grid_ratio < 1`。

| dataset | alignment_group | source_count | intersection_timestamp_count | union_timestamp_count | shared_grid_ratio | is_group_aligned | is_each_source_clean |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Bitcoin | Bitcoin_scenario_0_value | 2 | 201 | 366 | 0.549180327869 | 0 | 1 |
| CricketX | CricketX_scenario_0_value | 4 | 121 | 295 | 0.410169491525 | 0 | 1 |
| Geolife | Geolife_scenario_0_value | 4 | 1 | 595 | 0.00168067226891 | 0 | 1 |
| Lightning2 | Lightning2_scenario_0_value | 4 | 161 | 393 | 0.409669211196 | 0 | 1 |
| Lightning7 | Lightning7_scenario_0_value | 4 | 129 | 313 | 0.41214057508 | 0 | 1 |
| Wafer | Wafer_scenario_0_value | 4 | 62 | 149 | 0.41610738255 | 0 | 1 |


## 4. plato + union grid 是否把 shared_grid_ratio 提升到 1

验证通过。`unaligned_plato.csv` 中 `shared_grid_ratio_before < 1`，`shared_grid_ratio_after == 1`，`is_group_aligned_before == false`，`is_group_aligned_after == true`。`aligned_none.csv` 保持 `shared_grid_ratio_before == shared_grid_ratio_after == 1`。

| method | group_count | avg_shared_grid_ratio_before | avg_shared_grid_ratio_after | avg_group_alignment_error_bound |
| --- | --- | --- | --- | --- |
| aligned_none | 6 | 1 | 1 | 0 |
| unaligned_plato | 6 | 0.349883030909 | 1 | 1.04827443636 |


## 5. 对齐后是否每条 source 独立进入 PLA/Cold/Query

验证通过。每个 source 都独立产生 `point_query`、`range_sum`、`range_avg` 三类查询结果；每行结果均有正 segment 数、正压缩比、非负 speedup、非负 MAE 和非负总误差界。

参与验证的 source 示例：

| scenario_id | alignment_group | source_id | sensor_type |
| --- | --- | --- | --- |
| Bitcoin_scenario_0 | Bitcoin_scenario_0_value | Bitcoin_Open_virtual_0 | value |
| Bitcoin_scenario_0 | Bitcoin_scenario_0_value | Bitcoin_Open_virtual_1 | value |
| CricketX_scenario_0 | CricketX_scenario_0_value | CricketX_0 | value |
| CricketX_scenario_0 | CricketX_scenario_0_value | CricketX_1 | value |
| CricketX_scenario_0 | CricketX_scenario_0_value | CricketX_2 | value |
| CricketX_scenario_0 | CricketX_scenario_0_value | CricketX_3 | value |
| Geolife_scenario_0 | Geolife_scenario_0_value | 000_20081023025304_altitude | value |
| Geolife_scenario_0 | Geolife_scenario_0_value | 000_20081023025304_latitude | value |
| Geolife_scenario_0 | Geolife_scenario_0_value | 000_20081023025304_longitude | value |
| Geolife_scenario_0 | Geolife_scenario_0_value | 000_20081024020959_latitude | value |
| Lightning2_scenario_0 | Lightning2_scenario_0_value | Lightning2_0 | value |
| Lightning2_scenario_0 | Lightning2_scenario_0_value | Lightning2_1 | value |
| Lightning2_scenario_0 | Lightning2_scenario_0_value | Lightning2_2 | value |
| Lightning2_scenario_0 | Lightning2_scenario_0_value | Lightning2_3 | value |
| Lightning7_scenario_0 | Lightning7_scenario_0_value | Lightning7_0 | value |
| Lightning7_scenario_0 | Lightning7_scenario_0_value | Lightning7_1 | value |
| Lightning7_scenario_0 | Lightning7_scenario_0_value | Lightning7_2 | value |
| Lightning7_scenario_0 | Lightning7_scenario_0_value | Lightning7_3 | value |
| Wafer_scenario_0 | Wafer_scenario_0_value | Wafer_0 | value |
| Wafer_scenario_0 | Wafer_scenario_0_value | Wafer_1 | value |
| Wafer_scenario_0 | Wafer_scenario_0_value | Wafer_2 | value |
| Wafer_scenario_0 | Wafer_scenario_0_value | Wafer_3 | value |


压缩态查询指标示例：

| method | scenario_id | alignment_group | source_id | sensor_type | query_type | segments | compression_ratio | speedup | mae | max_error | avg_total_error_bound |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| aligned_none | Bitcoin_scenario_0 | Bitcoin_scenario_0_value | Bitcoin_Open_virtual_0 | value | point_query | 1 | 320 | 7.42857 | 3.22409e-14 | 8.61533e-14 | 3.24607e-14 |
| aligned_none | Bitcoin_scenario_0 | Bitcoin_scenario_0_value | Bitcoin_Open_virtual_0 | value | range_sum | 1 | 320 | 4.51923 | 3.29462 | 4.47669 | 3.29462 |
| aligned_none | Bitcoin_scenario_0 | Bitcoin_scenario_0_value | Bitcoin_Open_virtual_0 | value | range_avg | 1 | 320 | 4.14286 | 2.46025e-14 | 3.9968e-14 | 2.48224e-14 |
| aligned_none | Bitcoin_scenario_0 | Bitcoin_scenario_0_value | Bitcoin_Open_virtual_1 | value | point_query | 1 | 320 | 5.71429 | 5.23759e-14 | 1.40332e-13 | 5.27334e-14 |
| aligned_none | Bitcoin_scenario_0 | Bitcoin_scenario_0_value | Bitcoin_Open_virtual_1 | value | range_sum | 1 | 320 | 5.04255 | 3.29533 | 4.47767 | 3.29533 |
| aligned_none | Bitcoin_scenario_0 | Bitcoin_scenario_0_value | Bitcoin_Open_virtual_1 | value | range_avg | 1 | 320 | 4.23214 | 3.85292e-14 | 4.79616e-14 | 3.88867e-14 |
| aligned_none | CricketX_scenario_0 | CricketX_scenario_0_value | CricketX_0 | value | point_query | 262 | 0.916031 | 0.291139 | 0.0672147 | 1.41642 | 0.082454 |
| aligned_none | CricketX_scenario_0 | CricketX_scenario_0_value | CricketX_0 | value | range_sum | 262 | 0.916031 | 0.148295 | 19.9924 | 55.1642 | 20.0076 |
| aligned_none | CricketX_scenario_0 | CricketX_scenario_0_value | CricketX_0 | value | range_avg | 262 | 0.916031 | 0.163891 | 0.0171944 | 0.0711659 | 0.0324337 |
| aligned_none | CricketX_scenario_0 | CricketX_scenario_0_value | CricketX_1 | value | point_query | 255 | 0.941176 | 0.221591 | 0.0339032 | 0.289277 | 0.0479502 |
| aligned_none | CricketX_scenario_0 | CricketX_scenario_0_value | CricketX_1 | value | range_sum | 255 | 0.941176 | 0.166369 | 28.8989 | 78.4989 | 28.9129 |
| aligned_none | CricketX_scenario_0 | CricketX_scenario_0_value | CricketX_1 | value | range_avg | 255 | 0.941176 | 0.175689 | 0.00749731 | 0.0785275 | 0.0215443 |
| aligned_none | CricketX_scenario_0 | CricketX_scenario_0_value | CricketX_2 | value | point_query | 259 | 0.926641 | 0.183544 | 0.0479369 | 0.399794 | 0.0627368 |
| aligned_none | CricketX_scenario_0 | CricketX_scenario_0_value | CricketX_2 | value | range_sum | 259 | 0.926641 | 0.18254 | 36.3278 | 87.2126 | 36.3426 |
| aligned_none | CricketX_scenario_0 | CricketX_scenario_0_value | CricketX_2 | value | range_avg | 259 | 0.926641 | 0.45123 | 0.0158766 | 0.06557 | 0.0306765 |
| aligned_none | CricketX_scenario_0 | CricketX_scenario_0_value | CricketX_3 | value | point_query | 254 | 0.944882 | 0.308642 | 0.0867071 | 2.5797 | 0.100671 |
| aligned_none | CricketX_scenario_0 | CricketX_scenario_0_value | CricketX_3 | value | range_sum | 254 | 0.944882 | 0.186391 | 27.4739 | 88.9254 | 27.4878 |
| aligned_none | CricketX_scenario_0 | CricketX_scenario_0_value | CricketX_3 | value | range_avg | 254 | 0.944882 | 0.163572 | 0.0134737 | 0.155364 | 0.0274377 |
| aligned_none | Geolife_scenario_0 | Geolife_scenario_0_value | 000_20081023025304_altitude | value | point_query | 1 | 195.2 | 8 | 0 | 0 | 0 |
| aligned_none | Geolife_scenario_0 | Geolife_scenario_0_value | 000_20081023025304_altitude | value | range_sum | 1 | 195.2 | 3.2 | 0 | 0 | 0 |
| aligned_none | Geolife_scenario_0 | Geolife_scenario_0_value | 000_20081023025304_altitude | value | range_avg | 1 | 195.2 | 2.77193 | 0 | 0 | 0 |
| aligned_none | Geolife_scenario_0 | Geolife_scenario_0_value | 000_20081023025304_latitude | value | point_query | 3 | 65.0667 | 6 | 0.000802049 | 0.0120036 | 0.000924472 |
| aligned_none | Geolife_scenario_0 | Geolife_scenario_0_value | 000_20081023025304_latitude | value | range_sum | 3 | 65.0667 | 3.14 | 21.3897 | 68.6248 | 21.3898 |
| aligned_none | Geolife_scenario_0 | Geolife_scenario_0_value | 000_20081023025304_latitude | value | range_avg | 3 | 65.0667 | 2.83929 | 0.000267138 | 0.00157819 | 0.000389561 |
| aligned_none | Geolife_scenario_0 | Geolife_scenario_0_value | 000_20081023025304_longitude | value | point_query | 2 | 97.6 | 4.83333 | 0.004129 | 0.0182074 | 0.00421024 |
| aligned_none | Geolife_scenario_0 | Geolife_scenario_0_value | 000_20081023025304_longitude | value | range_sum | 2 | 97.6 | 3.45652 | 60.9572 | 107.721 | 60.9573 |
| aligned_none | Geolife_scenario_0 | Geolife_scenario_0_value | 000_20081023025304_longitude | value | range_avg | 2 | 97.6 | 4.57143 | 0.00354202 | 0.00923521 | 0.00362325 |
| aligned_none | Geolife_scenario_0 | Geolife_scenario_0_value | 000_20081024020959_latitude | value | point_query | 1 | 195.2 | 2.66667 | 0.000191153 | 0.00130631 | 0.000196653 |
| aligned_none | Geolife_scenario_0 | Geolife_scenario_0_value | 000_20081024020959_latitude | value | range_sum | 1 | 195.2 | 3.41304 | 28.3637 | 38.5286 | 28.3637 |
| aligned_none | Geolife_scenario_0 | Geolife_scenario_0_value | 000_20081024020959_latitude | value | range_avg | 1 | 195.2 | 2.68966 | 0.000101207 | 0.000486038 | 0.000106707 |

共 132 行，仅展示前 30 行。


当前查询仍然是 per-source compressed query：同一个 `alignment_group` 内有多个 source，但每个 source 独立输出三类查询结果。结果 CSV 中未发现 cross-source query 或 cross-source aggregation 字段。

## 6. 当前未实现内容

当前没有实现跨 source 压缩态联合查询。

当前 plato 是工程实现：linear interpolation + local error bound，不宣称完整复现 Plato。
