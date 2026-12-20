# 项目漏洞与集成修复说明

## 范围
对 UrbanIntelligence.zip 的副本进行修改；未修改原 ZIP、Git 历史、成员1原有六个代码文件、Models.h 或真实天津 CSV。修复包不含 .git、编译产物或第三方库。此处“漏洞”主要指编译、接口、逻辑及测试缺陷，不是完整的信息安全审计。

| 原问题 | 修复方式 | 验证 |
|---|---|---|
| TravelModeScope 缺失 | 从项目已有历史恢复作用域类，支持嵌套、恢复及个人方式 | GCC 核心集成与 main.cpp 语法检查 |
| estimateTravel 固定 Auto | 读取当前作用域；保持原始 bool 参数以兼容接口，具体模式由作用域选择 | 核心集成检验步行/骑行、个人步行/驾车、组内骑行；完整五种模式脚本待运行 |
| src/include 重复头文件，WeightedGraph 定义不一致 | 删除 src 下重复的三个头文件，去除未使用且未实现的 refreshEdgeWeights | 核心编译通过 |
| setCommonWindow 两份实现 | 删除 ScheduleBuilder 的内部版本，仅调用 GroupTimeCoordinator，个人交通方式用于首站、返程 | 多人调度测试通过 |
| PlanValidator 空壳 | 移入 validateRequest、路线合法性实现，声明 routeError 并由调度调用；保持 ScheduleBuilder.h 导出的原入口 | schedule 与 core integration 通过 |
| test_poi.csv / request.json 占位，group.json 缺失 | 补齐 18 条模拟数据和配套单人/多人请求，ID 与旧测试一致；删除无实际内容的 sample_poi.csv | 核心读取、单人及多人规划通过 |
| test_route.cpp 占位及重复文件名 | 搬移真实路线测试，移除等待键盘输入，加入断言 | 运行通过 |
| 就餐点被最近邻/2-opt 移动到不合法位置 | 先优化活动站，再在合法位置枚举餐厅，保留必去点；按需要尝试更少普通站点 | 新增 First/Middle/Last 回归测试通过 |
| allowDiscovery 未实际生效 | false 时只收集必去和个人偏好地点（仍排除禁去地点） | 源码修复，待更多组合测试 |
| 原 style.css 实际混入 JS；缺少 index.html | 使用最新提供的原始独立 HTML，提取原始 CSS、保留全部 DOM 和配图、移除内嵌演示 JS，接入 app.js；前端统一 Haversine 估算 | node --check、HTML ID 静态验证通过 |
| 交通测试固定旧 exe 路径，JS 距离公式和 C++ 不同 | 支持命令行传入 exe 路径；使用同一 Haversine 公式 | JS 语法通过，端到端待运行 |
| CMakeLists/说明文档占位 | 增加 CMake core/app 两种构建模式、独立测试目标和脚本、补齐开发文档 | 直接 GCC 构建成功；CMake 本身待本地验证 |
| 四叉树/堆旧命名 | App 注释与文档更新为 AVL；保留 TopKHeap.h 兼容名称 | 推荐和空间检索测试通过 |

## 已运行验证
GCC 14.2 / C++17，原有 test_data、test_avltree、test_avl_repository（真实 8837 条、15 次检索对照、3 次非法输入）、test_recommendation（15 项）、test_route、test_schedule，以及新增 test_core_integration 全部通过；main.cpp 语法检查通过。新增集成测试覆盖模拟与真实数据加载、单人三套方案、多人不同通勤方式、餐厅先/中/后置及编辑器撤销重做。测试运行日志见 CORE_TEST_RESULTS.txt。

## 尚未完成的验证和已知边界
- 当前环境没有 Boost 头文件、CMake 或能启动的 Chromium 内核。完整 JSON/会话/HTTP 编译、CTest 实际执行、test_io、test_editor 全量、test_transport、test_http、真实浏览器交互尚未验证。不要误称整个应用端到端通过。
- 路线为启发式：最近邻 + 2-opt + 就餐位置枚举及有限站数回退；不能保证遍历全部地点组合或全局最优。
- 交通时间为估算，不支持实时交通；bool localTravel 为既有兼容参数，实际模式由 TravelModeScope 决定；模拟数据为人工构造，不是实地认证地点。
- 原始数据质量与成员1的过滤规则保持不变；对天津行政边界内外的坐标尚未做正式核验。
- 完整版需本地安装 Boost >= 1.75（含 JSON、Asio、Beast）与 CMake 后按 README.md 构建。Windows 构建和运行未实测。

## 原始网页接入补充
- 原 HTML 为可独立双击的演示页面，内置 mockPlanner；不是原仓库的缺失页面设计，而是未入库的原始 UI。
- 集成版保留其视觉布局、样式、嵌入图及结构。将 data-photo 图片指向现有静态资源，替换内嵌脚本为 /app.js。
- GET /api/places 获取真实地点；POST /api/plan 发送 {op, request, form} 等命令，X-Weekend-Session 维持会话与编辑历史。无后端服务时报错，不再返回模拟规划成功结果。
- 本次静态核验 HTML ID 对齐、CSS 原样保留、JS 语法与接口路径；仍需有 Boost 的完整本地应用联调。
