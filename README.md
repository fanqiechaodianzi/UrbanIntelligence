# Weekend Explorer / UrbanIntelligence

天津 POI 个性化周末行程规划，五人数据结构课程项目。

## 构建（完整 JSON / 网页版）

需要 C++17 编译器、CMake 3.16+、Boost 1.75+（包含 Boost.JSON、Asio、Beast 头文件）。Boost.JSON 的实现已在 RequestIO.cpp 内单独包含，不再链接另一个 Boost.JSON 实现。Windows 推荐 Visual Studio 2022 C++ 工具链。若 Boost 不在默认路径，配置时加 `-DBOOST_ROOT=你的Boost目录` 或 `-DCMAKE_PREFIX_PATH=安装前缀`。

在项目根目录执行：

```bash
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

执行文件一般位于 `build/bin/Release/WeekendExplorer.exe`（Windows 多配置生成器）或 `build/bin/WeekendExplorer`（Linux/macOS）。Windows 可双击 `start_demo.bat`；Linux/macOS 执行 `./start_demo.sh`，然后浏览器打开 http://127.0.0.1:8787/ 。仅本机访问。启动脚本默认加载真实数据，命令行传入 `test` 可加载模拟数据。

命令行测试（模拟地点请求需使用模拟 CSV）：
```bash
./build/bin/WeekendExplorer data/test_poi.csv data/request.json
./build/bin/WeekendExplorer data/test_poi.csv data/group.json
```

Windows 将执行文件路径替换为实际 .exe 路径。

HTTP 测试：先使用模拟数据启动服务（18 条地点），再执行 `node tests/test_http.mjs 8787`；交通方式测试：`node tests/test_transport.mjs build/bin/WeekendExplorer`（Windows 指定实际 exe）。Node.js 20+。

## 无 Boost 的核心算法测试

```bash
cmake -S . -B build-core -DWEEKEND_BUILD_APP=OFF
cmake --build build-core --config Release
ctest --test-dir build-core -C Release --output-on-failure
```

也可直接使用 GCC：`bash tests/run_core_tests.sh`（需要 g++、ar、bash）。该脚本不依赖 CMake 或 Boost。完整测试和局限见 docs/FIX_REPORT.md。

## 数据

- data/tianjin_poi.csv：原始真实 OSM 天津数据（未修改）。
- data/test_poi.csv：18 条人工构造的模拟 POI；demo:* ID 仅用于测试。
- data/request.json、data/group.json：与模拟 CSV 配套的单人和多人请求。

所有交通时间均为基于直线距离、速度及固定附加时间的估算，不是实时导航。算法为启发式路线规划，不保证全局最优。

## 网页来源
frontend/index.html 和 style.css 使用原团队提供的“周末去哪儿_双击体验.html”页面布局、图片与样式；app.js 改用真实 HTTP 接口并保留编辑历史。集成版必须通过后端服务访问，不宜直接双击 HTML。
