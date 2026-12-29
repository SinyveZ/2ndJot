# Development · 开发与验证

## Quick start

2ndJot (双轨记, pronounced “Second Jot”) is an Objective-C / AppKit menu bar app. Use clang and Xcode Command Line Tools with a macOS 26+ SDK; Python 3 is also needed for checks and packaging.

```sh
./build.sh                       # /private/tmp/YinSu-build/2ndJot.app
./tools/check.sh                 # logged-in macOS GUI session required
./tools/preview.sh settings en   # disposable English settings preview
./tools/preview.sh settings zh-Hans
./tools/preview.sh prompts zh-Hans
```

The check script covers 31 app scenarios per language (62 total), localization resources, and two independent geometry checks. CI performs a smaller build and bilingual save smoke check. Coverage is not a passing result: see [VERIFICATION.md](launch/VERIFICATION.md) for actual runs. Local development uses Apple Silicon, macOS 27.2.1, and SDK 27.3; do not infer SDK 26 or other-machine compatibility from that environment.

App-owned text switches immediately through **Settings → General → App language**. The selection is saved as `uiLanguage`; it does not modify system `AppleLanguages`. Native macOS dialogs keep the macOS language, and existing data and folder names remain unchanged.

## 构建

`./build.sh` 使用 clang / ARC / AppKit，默认产出本机架构，最低部署目标 macOS 13。编译需要 macOS 26+ SDK；macOS 27 的交互光效属性经公开 Objective-C selector 在运行时调用，避免要求编译机必须具备 27 SDK。较早系统运行时使用 NSVisualEffectView。设置 `YIN_SU_BUILD_DIR` 可将构建放到另一个临时目录。

连续曲率的几何定义、屏幕近似精度和应用范围见 [G3 轮廓](G3_CORNERS.md)。`tools/check-g3.sh` 在应用场景检查前独立验证几何；`--corner-check` 覆盖最小尺寸、竖向便签、玻璃裁切、拖动命中和无窗口阴影。

图标由 `tools/build-assets.sh` 以源码矢量生成，并由 `iconutil` 打包为 ICNS；源码构建也包含这一步。

目录：`src/` 是应用源码，`tools/check.sh` 是隔离自检，`.github/workflows/build.yml` 是构建和双语文件写入检查，`docs/launch/` 收录首发准备与验证记录。

## 双语资源

`src/YSLocalization.h` 负责语言选择与回退；`src/Resources/en.lproj/` 和 `zh-Hans.lproj/` 各含 272 条 `Localizable.strings` 应用文字及本地化应用名称 `InfoPlist.strings`。构建将两个语言目录、提示词编辑规则和 MIT 许可复制进应用后签名。

默认 `system` 跟随系统偏好，在所支持语言中匹配，缺失翻译时回退到英文。“设置 → 通用 → 界面语言”提供跟随系统、简体中文、English；`uiLanguage` 可取 `system`、`zh-Hans`、`en`。菜单、设置、提示和错误即时更新，正文、自定义提示、快捷键、库路径和两组玻璃设置保持原样。

运行 `python3 tools/check-localization.py` 检查资源键、格式占位符与界面调用。`--localization-check` 检查切换后的正文／设置保留、布局、默认提示、偏好持久化及系统语言回退；是否通过以验证记录为准。

## Markdown 与待办

`YSMarkdown.h` 从 Foundation 的 [Markdown 源位置](https://developer.apple.com/documentation/foundation/nsattributedstring/key/markdownsourceposition)和块、行内语义计算显示范围。列号按 UTF-8 字节计，映射到原始 NSString 的 UTF-16 范围后才交给 TextKit。只在列表中识别 [GFM 任务标记](https://github.github.com/gfm/#task-list-items-extension)，代码块和普通正文里的方括号保留原样。表格、数学公式、图片与 Obsidian 插件语法没有专门的渲染器，链接只显示样式。

`YSMarkdownTextView.h` 是两个面板共用的纯文本编辑器。文字和标记始终留在原文中，光标所在行显示行内标记，复选框可直接点击。组字时暂停格式更新。勾选只替换方括号内的一个字符，通过 [AppKit 编辑通知](https://developer.apple.com/library/archive/documentation/Cocoa/Conceptual/TextEditing/Tasks/BatchEditing.html) 进入撤销和原有自动保存流程。草稿、便签格式和用户设置域保持不变。

`YSMarkdownChecks.h` 中的 `--markdown-check` 与 `--markdown-restore-check` 共享同一个临时目录，分进程检查勾选和恢复。`--markdown-editing-check` 单独检查格式、中文组字接口、选中多行、长文滚动和回车按键。统一从 `tools/check.sh` 运行。使用 `tools/preview.sh dark zh-Hans` 或 `tools/preview.sh light en` 查看两种窗口的清单示例。

## 复制全文

快捷输入框和便签的按钮读取各自编辑器的 [string](https://developer.apple.com/documentation/appkit/nstext/string)，以纯文本写入[剪贴板](https://developer.apple.com/documentation/appkit/nspasteboard/setstring%28_%3Afortype%3A%29)。手动复制独立于「保存后复制到剪贴板」设置。⌘C 仍由系统处理选区。

`--copy-button-check` 使用独立的 `NSPasteboard`，检查选区、Markdown 原文、空内容、多张便签、长提示、最小尺寸和复制反馈。仅允许从隔离应用运行。

## 回车与全局快捷键

快捷框的 `shiftReturnSaves` 默认关闭。通过 [NSTextViewDelegate 的命令回调](https://developer.apple.com/documentation/appkit/nstextviewdelegate/textview(_:docommandby:)) 处理换行和保存。组字时交还输入法。换行调用原有的清单续写逻辑，保存调用现有存盘和打开重试流程。便签保留 ↩ 换行、⌘↩ 另存。

`YSHotkey.h` 沿用 Carbon 和原快捷框的 `hotkeyKeyCode`、`hotkeyModifiers`、`hotkeyKeyLabel`。便签使用独立的 `stickyHotkey` 前缀，修饰键掩码为 0 时停用。两个动作按 `EventHotKeyID` 分流，参照本机 SDK 的 `CarbonEvents.h` 和 [HotKey 的事件分发实现](https://github.com/soffes/HotKey/blob/main/Sources/HotKey/HotKeysController.swift)。注册新组合成功才释放旧组合。非独占注册无法保证第三方应用没有相同快捷键。

`--return-mode-check` 通过应用事件队列检查回车互换、提示和清单行为。`--shortcuts-check` 直接向应用的 Carbon 回调投递事件，检查长按、录制、冲突、停用、恢复、焦点与已有数据。两个场景各用独立临时目录，不向系统投递键盘事件。实际全局呼出还需在目标机器上按键确认。

## 星星与提示词优化

[调研与示例](PROMPT_OPTIMIZATION.md)记录依据。[实际规则](../src/Resources/PromptOptimizer.md)作为单个文件随应用签名，每次请求原样读取。应用不在线下载规则。修改后需重建。测试时在两个编辑器分别点星星，检查原框优化、撤销、重做、取消、自动保存和等待时继续编辑。再启用独立预览，检查对照、复制与手动替换。

### 思考等级

[YSOptimizerEffort.h](../src/YSOptimizerEffort.h) 按服务商和完整模型 ID 匹配本地档位，供设置页和请求共用。编辑 ID 时立即刷新菜单，点“保存并使用”并成功写入或读回密钥后，按 `optimizerEffort.<服务商>.<模型 ID>` 记住选择。旧配置没有记录时优先用低，没有低则选菜单中最低可用选项。只有开关的型号初始关闭。选择“模型默认”会记住这个选择，发请求时省略思考参数。未知 ID 或自定义接入点只显示“模型默认”。没有联网探测。

| 服务商及文档 | 模型 ID | 固定 HTTPS 主机 | 可选档位 | 首次请求 |
| --- | --- | --- | --- | --- |
| [OpenAI](https://developers.openai.com/api/docs/guides/deployment-checklist) | `gpt-6-luna`（预填） | `api.openai.com` | 关闭、低、中、高、超高、最高 | `reasoning.effort=low` |
| [OpenAI](https://developers.openai.com/api/docs/guides/reasoning) | `gpt-6.3-astra`、`gpt-6.2-astra`、`gpt-6.2-sol` | `api.openai.com` | 低、中、高、超高、最高 | `reasoning.effort=low` |
| [DeepSeek](https://api-docs.deepseek.com/zh-cn/api/create-chat-completion/) | `deepseek-flash` | `api.deepseek.com` | 关闭、低、高、最高 | `reasoning_effort=low` |
| [Kimi 中国内地](https://platform.kimi.com/docs/api/chat) | `kimi-k3.1-pro` | `api.moonshot.cn` | 低、高、最高 | `reasoning_effort=low` |
| [通义千问，百炼北京](https://help.aliyun.com/zh/model-studio/deep-thinking) | `qwen-plus` | `dashscope.aliyuncs.com` | 关闭、开启 | `enable_thinking=false` |
| [智谱 GLM](https://docs.bigmodel.cn/cn/guide/capabilities/thinking) | `glm-5.3-flash` | `open.bigmodel.cn` | 低、高、最高 | `reasoning_effort=low` |
| [豆包，火山方舟北京](https://docs.volcengine.com/docs/ark/deep-thinking?lang=zh) | `doubao-seed-2-2-turbo-261215` | `ark.cn-beijing.volces.com` | 关闭、低、高、最高 | `reasoning_effort=low` |

切换到其他型号时，参照[百炼分档与别名映射](https://help.aliyun.com/zh/model-studio/qwen-api-via-openai-chat-completions)、[OpenAI 型号页](https://developers.openai.com/api/docs/models)与上表文档，只列实际生效的档位。请用账号已开通、支持非流式文本输出的模型。豆包也可填接入点 ID。新增型号要检查 `YSOptimizerAPIChecks.h` 中的档位和字段断言，避免多传一个优先级更高的思考开关。

- `YSOptimizerAPI.h` 使用固定的官方接口。OpenAI [Responses](https://developers.openai.com/api/reference/resources/responses/methods/create) 使用 `instructions` 与 `input`，显式设置 `store=false`。其余使用 Chat Completions 的单条 system 和单条 user 消息。没有工具定义或此前的聊天记录。一次性会话禁用缓存、凭据存储、Cookie 和重定向，接收上限 4 MiB，拒绝被截断、拒答或无法解析的返回值。取消、失败或关闭预览不会替换原文。服务商可能已接收请求并计费。
- `YSOptimizerSettings.h` 保存启用的服务商 ID、各自的模型 ID、每个模型的思考等级和预览偏好。`optimizerPreviewBeforeReplacing` 默认为假，勾选即保存，与密钥操作独立。`YSOptimizerKeys.h` 使用 Security.framework 的 SecItem 接口，以服务商 ID 区分钥匙串条目，在串行队列中读写。构建为 ad-hoc 签名，升级后系统可能再次询问授权，参见 [Apple TN3137](https://developer.apple.com/documentation/technotes/tn3137-on-mac-keychains)。避免记录请求、密钥、错误响应体或真实草稿。
- `YSOptimizerPanel.h` 为两种模式共用 [TextKit 全文替换](https://developer.apple.com/documentation/appkit/nstextinputclient/inserttext(_:replacementrange:))，用 [breakUndoCoalescing](https://developer.apple.com/documentation/appkit/nstextview/breakundocoalescing()) 将替换与前后输入分开。默认在原框应用结果，发出和写回前检查当前原稿、窗口、组字和关闭确认状态。原稿变化、清稿、关闭或取消时，尚未返回的钥匙串回调和网络回复均失效。可选预览模式保留独立快照和完整 Markdown 标记，复制优化稿不会改动正文。
- `--optimizer-check` 使用内存密钥、独立剪贴板、模拟响应和隔离应用，不发外网请求。两次 `--sticky-placement-check` 共用临时便签文件，分进程检查重启和离屏恢复。普通运行身份拒绝这些检查。真实模型的授权、计费和改写质量需要另外验证。

## 隔离自检

先构建，再运行 `./tools/check.sh`。需已登录的 macOS 图形会话。脚本先运行 G3、缩放弧线两组几何与本地化资源检查，再复制独立 bundle id 的临时应用；中英文各运行 31 个应用场景，共 62 个。假库、便签和草稿放在 `/private/tmp/YinSu-check.*` 的分语言目录，关闭系统剪贴板写入与 Obsidian 打开。`YIN_SU_ISOLATED=1` 使用每次运行独立的设置域，跳过旧设置迁移、全局快捷键注册和设置窗口位置保存。

测试保留临时目录供排查，不读写真实库。独立设置域名称为 `com.sinyve.YinSu.preview.<UUID>`，可能由系统保存在用户 Preferences 目录；不会覆盖 `com.sinyve.YinSu`。请勿在正式日常启动时设置这些变量。

`--draft-failure-check` 还检查无法解码的旧草稿不会被空编辑器删除。若读取失败后保存新输入，原文件先保留为同目录的 `editor-draft-unreadable-<UUID>.txt`；备份失败则不覆盖原文件。`--localization-check` 同时确认待打开／重试提示随语言更新。

内置检查：`--corner-check`、`--resize-check`、`--localization-check`、`--preview-isolation-check`、`--self-test`、`--settings-check`、`--layout-check`、`--ui-check --commit-check`、`--toggle-check`、`--open-failure-check`、`--confirm-check`、`--sticky-check`、`--sticky-restore-check`、`--draft-save-check`、`--draft-check`、`--pin-check`、`--glass-preferences-check`、`--glass-check`、`--save-button-check`、`--brand-check`。`--pin-check` 的减少动态效果变体另占一个场景。

图钉检查会验证最小尺寸下的左上位置、拖动命中和转换锚点、正文保留、动画中间帧与结束。脚本另用 `YIN_SU_REDUCE_MOTION=1`（仅隔离模式）验证减少动态效果；恢复便签检查同时验证状态标记存在且静止。

`--self-test` 单独调用默认会使用当前保存位置，必须传 `VOICE_NOTE_FOLDER_PATH`。`--settings-hotkey-check` / `--hotkey-switch-check` 会注册真实快捷键，不纳入常规隔离脚本。`--migrate-check` 会迁移设置，不要在真实设置上反复跑。

玻璃迁移读取实际持久化域，不依赖 `registerDefaults` 后的 `objectForKey:` 判断用户是否设置过。`quickGlassStyle` / `quickGlassInteractive` / `quickGlassTintStrength` 与 `stickyGlass…` 分别保存两组配置。旧共享键只在新快捷输入框键缺失时迁移，便签不会继承它们。

新增检查覆盖新默认差异、完整和部分旧配置迁移、重载和重复迁移、多张现有便签与新便签的外观作用范围、分别恢复默认、旧系统磨砂染色路径，以及两个入口和关闭便签另存。新增场景使用独立临时数据目录，避免干扰便签恢复检查。

## 界面预览

优先使用预览脚本，自动创建假库与独立应用：

```sh
./tools/preview.sh settings en
./tools/preview.sh settings zh-Hans
./tools/preview.sh prompts zh-Hans
./tools/preview.sh editor en
./tools/preview.sh light zh-Hans
./tools/preview.sh dark en
```

省略第二个参数时跟随系统。`YIN_SU_UI_LANGUAGE` 仅在隔离模式下初始化独立设置；不要用它覆盖日常设置。

脚本对应 `--preview-settings`、`--preview-editor`、`--preview-stickies`。便签预览以独立浅／深背景窗检查圆角；预览正文写入隔离草稿，勿直接在日常版执行预览参数。`tools/isolate-app.sh` 把目录和所选语言写入临时应用的 `YinSuPreviewDirectory` / `YinSuPreviewLanguage`；重新打开时恢复隔离数据、外部副作用开关及 `YIN_SU_UI_LANGUAGE`。临时应用英文名为 `2ndJot Preview`，中文名为“双轨记预览”。`--preview-isolation-check` 在清空隔离环境变量后检查重开路径。

手动验收：

- 设置的通用、便签和提示词三个页面、底部固定按钮、窄窗口与滚动；提示文字不截断、不压住控件。
- 中英文分别检查菜单、设置、保存／关闭提示与错误信息；切换后正文、自定义提示与偏好保持原样。系统对话框按 macOS 语言显示。
- 浅色／深色背景的玻璃、圆角、边缘；无黑色矩形阴影。
- 左上圆点拖动、图钉、便签缩放；输入法组合输入时回车先上屏。
- 自定义快捷键未变化；笔记落在原设置位置；打开失败保留正文。
- 首次用户选择库内文件夹，完成第一次保存与便签恢复。

UI 自检仅验证部分窗口与布局状态，不能证明液态玻璃的实际观感或输入法语音已通过。

## GitHub Actions

[构建和双语检查](https://github.com/SinyveZ/2ndJot/actions/workflows/build.yml)使用只读仓库权限，记录实际主机、SDK 与架构，检查双语资源，构建并验证签名、许可、提示词编辑规则与语言文件，再运行两组几何检查和中英文各一次假库 `--self-test`。它不运行完整 GUI 场景，不上传制品，也不发布 Release。

真实 Actions 运行链接、提交及结果只记在 [VERIFICATION.md](launch/VERIFICATION.md)。本地通过、工作流存在或 runner 配置正确都不能替代远端成功记录；CI 通过也不代表跨机首次下载安装或所有 macOS 版本通过。

## 发行

`./release.sh` 在 `dist/` 生成 `2ndJot-1.9.3-arm64.zip`、`2ndJot-1.9.3-source.zip` 和 `2ndJot-1.9.3-SHA256SUMS.txt`（应用架构后缀来自构建主机）。源码解压根为 `2ndJot-source`，保留 `src/Resources/`；白名单不包含 `.git`、历史发行物、本地设计探索或真实笔记。打包不等于公开发布。

测试和打包使用 Python 3。ZIP 由 `tools/zip-release.py` 写入 UTF-8 文件名标记并保留 Unix 可执行权限；构建时将 MIT 全文放入应用的 `Contents/Resources/LICENSE` 后再签名。

源码 ZIP 解压后应能直接运行 `./build.sh`。`./tools/prepare-public.sh` 另外生成 `.launch-work/` 下的干净目录，不包含旧 Git 历史与 dist，也不会上传或建库。物理应用包名为 `2ndJot.app`，应用内中文为“双轨记”、英文为“2ndJot”；可执行文件仍为 `YinSu`，设置域仍为 `com.sinyve.YinSu`，便签目录仍为 `~/Library/Application Support/YinSu`。更名不迁移或重命名用户笔记。

版本在 `src/Info.plist`，当前 1.9.3 / build 26。对外发布前更新 CHANGELOG、验证记录、双语截图与审阅材料，重新生成源码包及校验值，取得单独的公开授权后再发布。
