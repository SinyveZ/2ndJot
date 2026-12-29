# Changelog · 更新日志

## [1.9.3](https://github.com/SinyveZ/2ndJot/releases/tag/v1.9.3)（build 26，2026-12-30）

- 在“设置 → 提示词”按模型选择思考等级。支持低档的模型默认选低，点“保存并使用”后分别记住。DeepSeek 和豆包的预填模型从关闭思考改为低档，仍可手动关闭。未识别的模型 ID 使用服务商默认设置。
- Settings → Prompts now remembers the reasoning level for each provider and model. Low is the initial setting where supported, including the suggested DeepSeek and Doubao models that previously had thinking off. Unrecognized model IDs use the provider default.

## 1.9.2（源码版，build 25，2026-12-28）

- 快捷输入框和便签默认在原窗口优化全文。按一次 ⌘Z 撤销，按 ⇧⌘Z 重做。等待时再点一次转圈或继续编辑就能取消，失败时保留原文。
- 在“设置 → 提示词 → 优化结果”勾选“替换前在新窗口预览”，即可恢复对照、复制优化稿和手动替换。
- Quick Capture and sticky notes now revise prompts in place. Use ⌘Z to undo and ⇧⌘Z to redo. Click the spinner or keep typing to cancel. To compare versions first, enable **Preview in a separate window before replacing** in Settings → Prompts.

## 1.9.1（本地构建，build 24，2026-12-28）

- 星星能从口述中提炼目标和准确术语，按需补充与原意直接相关的核对方法。保留未决选择和授权范围。短请求可原样返回。见[对照样例与一手来源](docs/PROMPT_OPTIMIZATION.md)。
- 重新调整快捷输入框与便签右上四个图标的大小和笔画粗细，保留按钮顺序、间距和点击位置。
- Prompt editing now clarifies the intended outcome and suggests a relevant way to check it when the draft supports one. Short requests can stay as written. Both editors have more evenly weighted icons in the same positions.

## 1.9.0（本地构建，build 23，2026-12-28）

- 贴近 Dock 和屏幕边缘的便签重启后保留原坐标。原显示器断开时暂时找回拖动点，未移动或缩放的便签保留原位置。
- 快捷输入框和便签右上新增星星。用自己的 API Key 按需整理当前窗口的提示词，预览 Markdown 后复制或替换。替换可撤销，原文变动时会阻止覆盖。详见[规则和示例](docs/PROMPT_OPTIMIZATION.md)。
- Sticky notes keep their saved positions across restarts, including along the Dock. Both editors now offer optional prompt editing with your own provider key. Review the Markdown before copying or replacing. Undo restores the original.

## 1.8.1（本地构建，build 22，2026-12-28）

- 快捷输入框和每张桌面便签右上角新增「复制全文」。点击可复制整篇 Markdown 原文，保留选区、缩进和换行。空框不会清空剪贴板。
- Click **Copy All Text** in Quick Capture or any sticky note to copy the entire Markdown source, including indentation and line breaks. Your selection stays in place. An empty editor leaves the clipboard untouched.

## 1.8.0（本地构建，build 21，2026-12-26）

- 快捷输入框可互换回车和 Shift+回车的保存、换行操作。默认沿用回车保存。续写清单、默认提示和重试提示随设置变化。
- ⌃⇧K 直接新建便签并聚焦，保留快捷框草稿。两组快捷键可独立修改和恢复，录制时按 Delete 可停用便签快捷键。默认置底的便签在新建时暂时前置，结束编辑或切走后恢复。
- 修复长按 ⌘↩ 重复另存便签，以及录制结束时已排队的按键意外触发窗口的问题。
- Swap Return and Shift + Return in Quick Capture. Use Control + Shift + K to open a fresh sticky note without disturbing your draft. Configure both shortcuts independently in Settings. Holding Command + Return now saves a single copy.

## 1.7.1（本地构建，build 20，2026-12-26）

- 修复快捷框和便签选中待办时，复选框下透出 Markdown 标记的问题。复制和保存仍保留完整原文。
- Selected checkboxes now hide their Markdown markers in both editors. Copying and saving still preserve the original text.

## 1.7.0（本地构建，build 19，2026-12-26）

- 快捷输入框与便签实时显示常用 Markdown 格式。右键可切回原文。
- 点击复选框切换完成状态，⌘L 创建待办或批量转换选中的多行。便签回车、速记框 ⇧↩ 续写清单。空项再次换行结束清单。
- 保存时保留缩进与行尾空格。钉住成功才清掉快捷框草稿和撤销记录。打开已保存文件失败后再编辑，保留最新内容。
- Both editors now preview Markdown and support clickable tasks, multiline conversion with ⌘L and automatic checklist continuation. Saves preserve indentation and trailing spaces.

## 1.6.0（正式发布，build 18，2026-11-18）

[First public release · 首个公开版本](https://github.com/SinyveZ/2ndJot/releases/tag/v1.6.0)

- English and Simplified Chinese UI, following the system language by default. Switch immediately in Settings → General → App language without restarting.
- Language changes preserve note text, custom hints, shortcuts, save location, and glass settings. Native macOS dialogs keep the macOS language.
- The English brand is **2ndJot**, pronounced **Second Jot**; the Chinese name **双轨记** and D offset-track logo are retained. App and package filenames use `2ndJot`.
- Quick capture saves local Markdown to an Obsidian vault or becomes a desktop sticky note. Separate glass settings, shared G3 corners, matching resize arcs, and a stable diagonal resize cursor retain the existing design.
- Local drafts, save verification, failure recovery, and sticky-note restoration retain the existing storage identity and user settings.
- Preserve an existing capture draft when the app opens only Settings and then quits without showing the capture panel.
- Keep unreadable drafts intact; back up the original before saving new input. Language changes retain translated opening and retry prompts.

中文详细记录：

- 新增中英文界面，双语资源各 182 条；默认跟随系统，在“设置 → 通用 → 界面语言”中即时切换，无需重启
- 切换语言不改正文、自定义提示、快捷键、保存目录和玻璃设置；不修改系统 `AppleLanguages`，系统对话框遵循 macOS 语言
- 修复仅打开设置、未呼出速记框就退出时可能清空已有草稿的问题；双语检查覆盖后台启动与退出后的草稿保留
- 草稿读取失败时保留原文件，保存新输入前先备份原稿；切换语言后继续显示对应语言的打开中／回车重试提示
- 英文品牌统一为 **2ndJot**（读作 Second Jot）；应用包为 `2ndJot.app`，制品名为 `2ndJot-1.6.0-*`，中文名与 D Logo 保持不变

- 快捷输入框右上角新增软盘存盘按钮，与图钉并列；软盘与回车共用 Markdown 保存和失败重试流程
- 快捷输入框、桌面便签的玻璃风格、染色强度和交互光效分别设置，可分别恢复默认
- 默认输入框为标准玻璃、10% 染色；便签为标准玻璃、50% 染色，钉下后自动切换外观
- 旧版共享玻璃效果迁移给快捷输入框，保留原有效果；现有和新建便签使用独立配置

- 应用更名「双轨记」（2ndJot），保留原设置域、可执行文件和本机数据目录
- 统一采用 D「错位双轨」Logo：输入框左上圆点、菜单栏和应用图标共用原创实心矢量路径
- README、开源介绍、小红书文案与图解同步新名称和「主线继续，灵感先记」的定位
- 便签直接把左上 Logo 换为图钉，保留按住拖动；移除顶部中央状态签
- 转换便签时固定窗口上沿与左边缘，避免控件跳位
- 输入框、便签、设置分组卡片、应用图标与自绘图解统一连续曲率轮廓，直边与转角达到 G3 连接
- 玻璃、旧系统磨砂、染色与正文由同一条轮廓裁切，缩放和恢复时同步更新
- 右下两条缩放短弧沿窗口的真实 G3 轮廓等距内缩，避免独立小圆角与边缘弧度不一致
- 修复缩放区使用十字光标的问题，改为对角缩放光标；拖动期间保持同一光标，松开后交回系统管理
- 转换为便签时标记淡入并轻压，恢复旧便签时保持静止，尊重系统“减少动态效果”
- 增加图标资源、左上拖动命中、转换锚点、动画结束与正文保留检查

- 设置改为可缩放窗口与可滚动分组，底部“完成”按钮固定可见
- 顶部提示为图钉预留空间，保存位置增加明确的库检测提示
- 默认路径按当前用户主目录生成，保留原路径与所有已配置设置
- 新增独立设置与临时数据的自检脚本，构建明确以 macOS 13 为最低部署目标
- 修正源码包目录，增加架构标记、SHA-256、双语文档与贡献入口
- 准备双语开源材料、私有仓库验证流程与小红书文案；公开发布另行确认，实际本地及 CI 结果见验证记录

## 1.5.2（2026-10-30）

- 保存后先读回校验，再把已落盘的绝对文件路径直接交给 Obsidian，避免库名／相对路径查找失败和新文件索引时序问题
- 打开请求经系统确认后才清空速记正文；打开失败时保留正文，回车仅重试打开，不重复创建 Markdown
- 未保存的速记正文自动暂存，误关窗口或重启后可恢复；成功保存并打开后才清除草稿

## 1.5.1（2026-10-24）

- 修复便签缩放时左上拖动圆点跟随移动，现始终固定在左上角
- 设置页改用清晰的系统分段控件切换“通用／便签”，并恢复底部按钮和说明的完整留白

## 1.5.0（2026-10-24）

- 新增可持久化的多桌面便签：速记图钉转换、独立编辑、置顶／置底、右下缩放、重启恢复
- 快捷键继续呼出独立速记框；便签普通回车换行，Command + 回车另存速记
- 菜单栏新增空白便签与显示全部便签；设置新增便签 tab 和关闭策略
- 根视图圆角裁切修复液态玻璃四角矩形底色；保持无窗口阴影与左上圆点拖动

## 1.4.0（2026-10-23）

- 项目更名「音速」（YinSu），bundle id 改为 com.sinyve.YinSu，旧版设置自动迁移
- 将项目迁移到独立 Git 仓库
- 内部符号前缀 VNB → YS，日志改为 /tmp/YinSu.log

## 1.3.0（语音速记）

- 设置中新增输入字体、字号（12–48）调节，立即生效

## 1.2.0（语音速记）

- 面板改为液态玻璃（macOS 26+ NSGlassEffectView），新增标准/通透、交互光效、轻灰染色设置
- 修复浅色背景下四角黑色直角（窗口阴影导致）

## 1.1.0（语音速记）

- 去除标题与快捷键标签；左上磨砂圆点内嵌 waveform 标志；灰字提示可自定义
- 菜单栏图标支持左键直接打开输入框

## 1.0.0（语音速记）

- 菜单栏应用、全局快捷键呼出、回车保存到 Obsidian、二次确认、自适应高度、拖动移位、设置窗口（保存路径 / 快捷键 / 冲突检测 / 登录启动）
