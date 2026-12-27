<a name="chinese"></a>

# 双轨记 · 2ndJot

**主线继续，灵感先记。**

[English](#english) · [更新日志](CHANGELOG.md) · [参与贡献](CONTRIBUTING.md)

双轨记是一款 macOS 速记工具：在 AI 执行任务时，或在任意工作占用主进程时，有新想法，先记下来，存为本地 Markdown，或钉成桌面便签。

![快捷输入框与桌面便签](docs/media/workflow-preview.png)

## 为什么做双轨记

我在用 AI 做 vibe coding 时，会遇到这样的情况：AI 编程工具（harness）还在执行当前的任务，我的思路已经往前走了。有时是接下来想做的调整，有时是另一个方向的想法。

但这时我没法直接把它们发给 AI：它还在工作，或者我需要顾及额度限制，或是我的注意力有限，不足以同时推进多个工作。我需要先把这些想法记下来，等合适的时候再发给它。

所以我做了双轨记。当前任务继续跑，我按一下快捷键，把想法先记下来：存进 Obsidian，或留成桌面便签，稍后再整理或推进。

“双轨”就是这两条同时进行的线：一条是正在推进的工作，一条是先记下、稍后处理的想法。

## 快捷输入与桌面便签

默认按 **⌃⇧Space（Control + Shift + Space）** 呼出快捷输入框。

| 去向    | 怎么做                                                      |
| ----- | -------------------------------------------------------- |
| 存进笔记库 | 按回车或点击软盘，保存为独立的 `.md` 文件；可在保存后自动打开 Obsidian。             |
| 留在桌面上 | 点击图钉，变成便签；内容、位置、层级和尺寸自动保留。关闭时亦可选择是否另存为 Markdown。便签可存在多个。 |

从 1.8.1 源码版起，点快捷输入框或便签右上角的**复制全文**按钮（两张叠放的纸），即可复制当前窗口的 Markdown 原文。按钮短暂变成对勾。只想复制选中的文字时，按 **⌘C**。

便签里回车换行，**⌘↩** 另存为 Markdown。拖动左上圆点移动窗口，拖动右下角调整便签大小。输入框和便签的玻璃外观可分别设置。

你可以沿用当前输入法，包括它提供的语音输入，让空中飞行的新灵感更快落在纸面上。

重启后，贴着屏幕边缘放的便签也会回到原位。如果拔掉显示器后左上角拖动点完全在屏幕外，便签会暂时移到能看见的地方。只要没移动或缩放它，接回显示器再打开双轨记，仍会按原位置恢复。

## 用星星整理提示词（1.9 源码版）

1. 点快捷输入框或便签右上角、复制按钮左边的星星。首次会打开 **设置 → 提示词**。选择 OpenAI、DeepSeek、Kimi、通义千问、智谱 GLM 或豆包，填入自己的 API Key，确认模型 ID，点 **保存并使用**。保存时不会发出请求。
2. 回到原窗口，点星星。即使只选中一小段，也会把**当前窗口全文**和[编辑规则](src/Resources/PromptOptimizer.md)发给选定的服务商。模型只负责改写，短句可以保留原样，复杂请求按需加上 Markdown 标题和列表。
3. 在 **原文** 和 **优化稿** 之间切换，核对数字、限制和语气。点 **复制优化稿** 就能直接粘贴给 AI。点 **替换原文** 后可按 **⌘Z** 撤销。如果原文已经改动，只能复制，避免覆盖刚写的内容。

[规则依据与改写示例](docs/PROMPT_OPTIMIZATION.md) · [设置截图](docs/media/optimizer-setup-zh-Hans.png) · [预览截图（模拟回复）](docs/media/optimizer-preview-zh-Hans.png)

## 快捷键与回车习惯（1.8 源码版）

按 **⌃⇧K（Control + Shift + K）** 直接新建一张空白便签，光标已就位。快捷输入框里的草稿会保留。两组快捷键都能在“设置 → 通用 → 全局快捷键”里单独录制或恢复默认。录制便签快捷键时按 Delete 可以停用它。

快捷输入框默认 **回车保存，Shift + 回车换行**。常写多行 Markdown 时，可在“设置 → 通用 → 快捷输入框的回车键”选择 **回车换行，Shift + 回车保存**。换行键也负责续写待办和结束清单。便签里的按键保持不变。

## 用便签做待办清单（1.7 起）

![双轨记里的周末清单](docs/media/markdown-sticky-dark.png)

在速记框或便签里输入 `- [ ] 买牛奶`，也可以选中几行文字按 **⌘L**，一次变成清单。点击方框就能勾选或取消，**⌘Z** 可以撤销。把光标放在一条待办里按 **⌘L** 也能切换完成状态。

| 操作 | 快捷输入框（默认） | 桌面便签 |
| --- | --- | --- |
| 在行末续写下一项 | ⇧↩ | ↩ |
| 在空待办上结束清单 | ⇧↩ | ↩ |
| 存成独立 Markdown 文件 | ↩ | ⌘↩，原便签保留 |

标题、粗体、斜体、删除线、代码、引用、列表和链接会随输入显示样式。右键选择“显示 Markdown 原文”可查看和编辑全部标记。勾选会在原文中写入 `- [x]`。另存的文件是当时的副本，之后勾选便签不会改动已有文件。

## 开始使用

安装包适用于 **Apple Silicon Mac**，最低系统版本为 macOS 13。

[下载 v1.6.0 安装包](https://github.com/SinyveZ/2ndJot/releases/download/v1.6.0/2ndJot-1.6.0-arm64.zip) · [源码包](https://github.com/SinyveZ/2ndJot/releases/download/v1.6.0/2ndJot-1.6.0-source.zip) · [SHA-256 校验值](https://github.com/SinyveZ/2ndJot/releases/download/v1.6.0/2ndJot-1.6.0-SHA256SUMS.txt) · [发布说明](https://github.com/SinyveZ/2ndJot/releases/tag/v1.6.0)

也可以[从源码构建](docs/DEVELOPMENT.md)。

1. 下载并解压安装包，将 `2ndJot.app` 放入“应用程序”文件夹。
2. 打开应用，右键菜单栏图标，在 **设置 → 通用 → 保存位置** 选择 Obsidian 库或库内文件夹。
3. 按 **⌃⇧Space**，输入想法，回车存盘，或点击图钉留为便签。便签可同时存在多个。
4. 退出快捷输入时，按下Esc或再次按下快捷键 **⌃⇧Space 即可。**

Markdown 保存位置需要选择 Obsidian 库；桌面便签可以独立使用，无需 Obsidian。菜单栏图标左键呼出输入框，右键打开菜单。

安装包尚未经过 Apple 公证；首次打开若被 macOS 拦截，可参考 [Apple 官方说明](https://support.apple.com/en-us/102445)。

## 中英文界面

支持简体中文与 English，默认跟随系统语言。在 **设置 → 通用 → 界面语言** 中随时切换，无需重启。

## 本地记录

日常速记、保存、便签和复制在本机完成，无需注册账号。提示词优化可选，配置后只有点击星星才会发送正文。密钥按服务商存入这台 Mac 的钥匙串。API 费用与数据保留取决于服务商，发送前请去掉敏感信息。Obsidian 的同步和输入法的语音服务由它们各自控制。

## 反馈与贡献

欢迎通过 [Issues](https://github.com/SinyveZ/2ndJot/issues) 反馈使用感受和问题。构建与开发见[开发说明](docs/DEVELOPMENT.md)，提交修改前请阅读[贡献指南](CONTRIBUTING.md)。

## 许可证

[MIT](LICENSE)。

---

<a name="english"></a>

# 2ndJot · 双轨记

**Stay on track. Jot it down.**

[简体中文](#chinese) · [Changelog](CHANGELOG.md) · [Contributing](CONTRIBUTING.md)

2ndJot is a quick capture app for macOS. If an idea comes to you while AI is running a task or you’re focused on other work, jot it down and save it as local Markdown or pin it to your desktop as a sticky note.

![Quick capture and desktop sticky notes](docs/media/workflow-preview.en.png)

## Why I built 2ndJot

When I’m vibe coding, I’m often thinking ahead while my AI coding tool (the harness) is still working on the current task. Sometimes I think of a change I want to make next. Other times, I get an idea that takes me in a different direction.

I can’t always send those ideas to the AI right away. The tool may still be busy, I may need to watch my usage limits, or I may only be able to focus on one task at a time. I need somewhere to jot down these ideas until it’s a good time to send them.

That’s why I built 2ndJot. While the current task keeps running, I press a shortcut and jot down the idea. I can save it to Obsidian or pin it to my desktop, then sort it out or act on it later.

The Chinese name, 双轨记, refers to those two tracks. One is the work already underway. The other is for ideas I’ve set aside for later.

## Quick Capture and desktop sticky notes

By default, press **Control + Shift + Space** to open Quick Capture. You can change the shortcut in Settings.

| Where it goes | What to do |
| --- | --- |
| Your note library | Press Return or click the floppy disk icon to save a separate `.md` file. You can have 2ndJot open it in Obsidian after saving. |
| Your desktop | Click the pin to make a sticky note. Its text, position, window level, and size are kept automatically. When you close a note, you can choose whether to save a Markdown copy. You can keep **multiple desktop sticky notes at the same time**. |

In source builds from 1.8.1, click **Copy All Text** (two overlapping pages) in the upper right of Quick Capture or any sticky note. A checkmark briefly confirms that the entire Markdown source was copied. Use **Command + C** to copy just the selection.

In a sticky note, press Return for a new line or **Command + Return** to save a Markdown copy. Drag the circle at the upper left to move the window, or drag the lower right corner to resize a sticky note. Quick Capture and sticky notes have separate glass settings.

Keep using your usual input method, including any voice input it offers, to get a fleeting idea onto the page a little faster.

Sticky notes reopen where you left them, even along the Dock. If a disconnected display leaves the drag handle offscreen, the note appears on a connected display temporarily. Leave its position and size alone to recover the original placement the next time you launch with that display connected.

## Polish a prompt (1.9 source build)

1. Click the stars next to Copy All Text in either editor. On first use, **Settings → Prompts** opens. Pick OpenAI, DeepSeek, Kimi, Qwen, GLM or Doubao. Enter your API key, check the model ID and click **Save & Use**. Saving sends no request.
2. Return to the editor and click the stars. This sends **the entire current draft**, even with a selection, plus the [editing rules](src/Resources/PromptOptimizer.md) to the selected provider. The rules ask the model to edit the prompt, preserve short requests and use Markdown where it helps.
3. Switch between **Original** and **Revised** to check the wording. Choose **Copy Revision** to keep the original, or **Replace Original** to apply the edit. Press **⌘Z** to undo. Editing the original disables replacement while the texts differ.

[Principles and examples in Chinese](docs/PROMPT_OPTIMIZATION.md) · [Setup](docs/media/optimizer-setup-en.png) · [Preview with a simulated response](docs/media/optimizer-preview-en.png)

## Shortcuts and Return (1.8 source build)

Press **Control + Shift + K** to start typing in a new blank sticky note. Your Quick Capture draft stays intact. Change or reset either shortcut in **Settings → General → Global Shortcuts**. Press Delete while recording the sticky note shortcut to disable it.

By default, Return saves and Shift + Return adds a line. For longer Markdown drafts, go to **Settings → General → Return in Quick Capture** and choose Return for a new line and Shift + Return to save. The new line key also continues and ends checklists. Sticky note keys stay the same.

## Make a checklist (since 1.7)

![Weekend checklist in a sticky note](docs/media/markdown-sticky-light.png)

Type `- [ ] Buy milk` in Quick Capture or a sticky note. You can also select several lines and press **⌘L** to turn them into a checklist. Click a box or press **⌘L** on a task to toggle it. Press **⌘Z** to undo.

| Action | Quick Capture (default) | Sticky note |
| --- | --- | --- |
| Add a task at the end of a line | Shift + Return | Return |
| Finish the list on an empty task | Shift + Return | Return |
| Save a Markdown copy | Return | Command + Return keeps the sticky open |

Both editors style headings, bold, italics, strikethrough, code, quotes, lists and links as you type. Right-click and choose **Show Markdown Source** to edit every marker. Completed tasks use `- [x]`. Each saved file is a snapshot. Checking a task later only updates the sticky note.

## Getting started

The installer requires an **Apple Silicon Mac** and macOS 13 or later.

[Download v1.6.0 for Mac](https://github.com/SinyveZ/2ndJot/releases/download/v1.6.0/2ndJot-1.6.0-arm64.zip) · [Source ZIP](https://github.com/SinyveZ/2ndJot/releases/download/v1.6.0/2ndJot-1.6.0-source.zip) · [SHA-256 checksums](https://github.com/SinyveZ/2ndJot/releases/download/v1.6.0/2ndJot-1.6.0-SHA256SUMS.txt) · [Release notes](https://github.com/SinyveZ/2ndJot/releases/tag/v1.6.0)

You can also [build from source](docs/DEVELOPMENT.md).

1. Download and unzip the installer, then move `2ndJot.app` into Applications.
2. Open the app and right-click its menu bar icon. In **Settings → General → Save Location**, choose an Obsidian vault or a folder inside it.
3. Press **Control + Shift + Space** and enter a thought. Press Return to save it or click the pin to keep it as a sticky note. You can keep multiple desktop sticky notes open at once.
4. To close Quick Capture, press **Esc** or press the same shortcut again (**Control + Shift + Space** by default).

Saving Markdown requires an Obsidian vault. Desktop sticky notes work on their own, without Obsidian. Left-click the menu bar icon to open Quick Capture, and right-click it to open the menu.

<a name="compatibility-and-first-launch"></a>

Apple has not notarized the package. If macOS blocks it on first launch, see [Apple’s instructions](https://support.apple.com/en-us/102445).

## English and Simplified Chinese

2ndJot supports English and Simplified Chinese and follows your system language by default. Switch at any time in **Settings → General → App language**. The change takes effect immediately, without restarting.

## Local storage

Capturing, saving and copying notes work locally without an account. Prompt optimization is optional. Once configured, clicking the stars sends the current text to your provider. API keys are stored separately in this Mac’s Keychain. Remove sensitive information first. Your provider handles billing and data retention. Obsidian manages its own sync, and your input method handles any dictation service it provides.

## Feedback and contributions

Share feedback or report a problem in [Issues](https://github.com/SinyveZ/2ndJot/issues). See the [development notes](docs/DEVELOPMENT.md) for build instructions and read the [contribution guide](CONTRIBUTING.md) before submitting changes.

## License

[MIT](LICENSE).
