# 2ndJot 1.7.1 · 复选框选区显示

2026-12-26，macOS 27.2.1，Apple Silicon，SDK 27.3，build 20。

- 在隔离的快捷框和便签复现选中时露出标记。AppKit 可用[选区前景色](https://developer.apple.com/documentation/appkit/nstextview/selectedtextattributes)覆盖透明文字。修复后在 [TextKit 字形生成阶段](https://developer.apple.com/documentation/appkit/nslayoutmanagerdelegate)仅将任务标记显示为等宽空格，保持原文和复选框位置。
- 对比 16 点字号的实窗截图，验证全选、部分选中、取消选择、已完成和未完成项混排，切到原文模式可见标记。两种窗口的自动测试直接核对选区中的字形、方框坐标和独立剪贴板中的 Markdown，无需覆盖系统剪贴板。
- `./tools/check.sh` 两种语言各 25 个应用场景，共 50 个全部通过，包含新增选区检查。185 个双语键、两组几何和后台草稿保留检查通过。严格签名校验通过。
- 先备份再更新并重启。重启后草稿与备份逐字节一致，便签记录和偏好一致，登录启动保留。启动日志显示快捷键注册成功。未实测物理按键呼出、其他机器或云端 CI。未对外发布。

# 2ndJot 1.7.0 · Markdown 与待办

2026-12-26，本机 macOS 27.2.1、Apple Silicon、clang 和 macOS SDK 27.3，build 19。使用隔离身份、临时笔记库和独立偏好运行自检，禁用自动打开 Obsidian 和写入系统剪贴板。

- `./build.sh` 和严格签名校验通过。本机安装包为 arm64、ad-hoc 签名。
- `./tools/check.sh` 中英文各 25 个应用场景，合计 50 个全部通过，另通过 185 个双语资源键、两种语言的后台草稿保留、G3 几何和缩放弧线检查。
- 用 AppKit 鼠标事件点击两个窗口的任务框，验证单字符写回、撤销和重做、已勾选大写 X、图钉转换、自动写盘、进程重开、保存文件和打开失败后继续编辑。文件保住首行缩进和末尾双空格。钉住后快捷框不再带着上一条的撤销记录。
- 验证中文、emoji、CRLF 和 Unicode 换行、嵌套任务、代码示例、链接、编辑行显隐、原文模式、变更字体及滚动后点选。通过应用菜单触发 ⌘L，另测选中多行转换、退格移除方框和空任务结束清单。经应用事件队列验证快捷框 ⇧↩、便签 ↩ 与 ⌘↩ 另存。
- 测试曾在窗口取得焦点前发送按键，现等待目标编辑器获得键盘焦点。临时目录重开时 macOS 可能把已存在的 `/private/tmp` 路径规范化为 `/tmp`，隔离检查已统一校验实际目录。
- 检查了 [中文快捷框](../media/markdown-quick-dark.png)、[中文便签](../media/markdown-sticky-dark.png)、[英文快捷框](../media/markdown-quick-light.png)、[英文便签](../media/markdown-sticky-light.png) 的深浅背景实窗。
- 本机从 build 18 更新前已备份。旧进程正常退出时移除了磁盘草稿，启动新版前从备份恢复。新版启动后核对草稿字节、便签记录和应用偏好均与退出前一致，登录启动仍启用。没有更改输入法配置。
- 本地生成 arm64 应用包、源码包和 SHA-256 清单，校验通过。应用包解压后严格验签通过，源码包解压重建后，可执行文件与本机安装的 build 19 逐字节一致。
- 组字校验使用 AppKit 的标记文本接口。未实测真实语音听写、其他机器、其他 macOS 版本或新版云端 CI。未公证或对外发布。

# 2ndJot v1.6.0 发布前验证记录

日期：2026-11-17。验证版本：**1.6.0（build 18）**。中文名“双轨记”，英文名 **2ndJot**，读作 Second Jot。以下记录来自公开前的私有测试阶段。

## 本地环境与检查

主机为 Apple Silicon / macOS 27.2.1，clang / macOS SDK 27.2；应用包为 arm64，最低部署目标 macOS 13。ad-hoc 签名，无 Developer ID／Apple 公证。

- `tools/check-localization.py`：中英文各 **182 条资源**，键、非空值、NSString 格式参数和应用名检查通过。
- `tools/check.sh`：中文和英文各 **22 个应用场景，共 44 项**通过。覆盖保存、失败重试、草稿、便签恢复、外观配置、图钉动效、品牌、G3 遮罩、缩放及语言切换。
- 新增语言切换检查：正文、便签对象／位置、原设置、自定义提示保持不变；默认提示随语言更新；最窄设置窗口两页布局、偏好持久化与系统回退通过。便签层级按钮的辅助标签同步切换也纳入检查。
- 两种语言均额外确认：仅启动后台／设置、未呼出速记框就退出后，已有草稿仍完整保留。
- 新增非法 UTF-8 草稿检查，确认空编辑器不删除原稿，保存新输入前保留原始字节备份；另在中英文各做一次文件权限为 `000` 的实际读取失败检查，退出设置后原稿完整。语言切换检查同时覆盖打开中与回车重试提示。
- G3：803,142 项断言、378 个矩形、23,050 个三次片段；最大认证误差 0.001994230 点，低于 0.003 点限制。
- 缩放短弧：16,291 项断言、6,168 个采样点；最大偏移误差 0.000189336 点、间距误差 0.000093613 点。
- 原生界面工具实际查看英文快捷框、便签、通用设置、便签设置，操作 English → 简体中文；英文示例正文在切换后保持不变。已导出 build 18 的中英文真实窗口原图。
- 已安装 build 18，并在实际安装包中切换到英文体验。升级前后比较确认：原快捷键、保存位置、字体、提示、玻璃设置、草稿及便签内容均保留；仅新增语言偏好，设置窗口位置按正常操作保存。登录启动状态仍启用。

应用默认跟随系统，设置中可即时切换简体中文或 English。不更改系统 AppleLanguages。系统原生文件选择器、文件夹名等仍遵循 macOS 自身语言。

## 打包与兼容

标准包名 `2ndJot.app`；保留执行文件 `YinSu`、bundle id `com.sinyve.YinSu`、设置域、草稿／便签目录和已有笔记位置。标准 MIT 全文随应用资源一起签名。

制品名为 `2ndJot-1.6.0-arm64.zip`、`2ndJot-1.6.0-source.zip` 与 `2ndJot-1.6.0-SHA256SUMS.txt`。源码采用白名单，不包含旧 Git 历史、历史 dist、本地设计探索、真实笔记或用户设置；ZIP 保留 UTF-8 文件名、可执行权限与符号链接。归档完整性、可执行权限与 SHA-256 校验通过；源码包解压重建、严格签名验证及中英文临时库保存检查通过。

## GitHub 与验证边界

公开前，[SinyveZ/2ndJot](https://github.com/SinyveZ/2ndJot) 已推送白名单源码，并通过 GitHub API 确认可见性为 private。

2026-11-17，[GitHub Actions 第一次运行](https://github.com/SinyveZ/2ndJot/actions/runs/44022113186) **通过**，对应源码提交 [`8823915`](https://github.com/SinyveZ/2ndJot/commit/8823915941ec3a7f5c48bb0633c22cd7a170a027)。实际日志确认：

| 项目 | 实际结果 |
| --- | --- |
| 云端环境 | `macos-26`；macOS 26.7.2；macOS SDK 26.5；arm64 |
| 本地化资源 | 中英文各 182 条资源、两种应用名称，键／值／格式参数检查通过 |
| 构建与签名 | clang 构建成功；严格签名验证通过；MIT 与两套语言资源和源码逐文件一致 |
| 几何 | G3 连续曲率与内缩缩放短弧两组检查通过 |
| 双语保存 | en 显示 2ndJot、zh-Hans 显示双轨记；两种语言均在各自临时库成功写入 Markdown |

**English summary:** All 44 local application scenarios passed across English and Simplified Chinese. The linked GitHub Actions run also passed on macOS 26.7.2 / SDK 26.5 / arm64: build, signature and bundled resources, both geometry checks, and one isolated Markdown save per language. Full GUI interactions and live language switching were tested locally, rather than in CI. These checks were performed before public release.

另一台 Mac 从实际下载开始的首次安装尚未验证，当前 ad-hoc 包不能声称默认通过 Gatekeeper。Intel、macOS 13–26 的实际 GUI、输入法真实语音／组合输入及长期使用仍需实机验证。所有自动写入检查均使用隔离临时库，不操作真实笔记或输入法配置。
