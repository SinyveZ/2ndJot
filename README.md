<a name="chinese"></a>

# 双轨记 · 2ndJot

**主线继续，灵感先记。**

[English](#english) · [更新日志](CHANGELOG.md) · [参与贡献](CONTRIBUTING.md)

双轨记是一款 macOS 菜单栏速记工具。AI 还在跑上一个任务，你已经想到了下一条提示词。按 **⌃⇧Space** 记下来，钉成桌面便签，或存进 Obsidian。等准备好发给 AI 时，点右上角的星星，直接在原窗口整理提示词，再复制出去。

<p align="center">
  <img src="docs/media/optimizer-draft-zh-Hans.png" width="480" alt="快捷输入框里的口述草稿，要求先排查 CSV 导出范围，暂不改代码。星星按钮在右上角。"><br>
  <a href="#prompt-zh">看看这段口述整理后的样子 ↓</a>
</p>

> **[1.9.2 源码](https://github.com/SinyveZ/2ndJot/archive/refs/heads/main.zip)** 默认在原窗口优化提示词，按 **⌘Z** 即可还原。也支持 Markdown 待办、全文复制和便签原位恢复。[从源码构建](#build-mac)即可使用。
>
> **[下载 v1.6.0 安装包](https://github.com/SinyveZ/2ndJot/releases/download/v1.6.0/2ndJot-1.6.0-arm64.zip)** 可直接使用速记、便签和 Markdown 存盘，尚未包含上述新功能。

## 为什么做双轨记

我在用 AI 做 vibe coding 时，AI 编程工具（harness）还在执行当前的任务，我的思路已经往前走了。有时是接下来想做的调整，有时是另一个方向的想法。

但这时我没法直接把它们发给 AI。它还在工作，或者我需要顾及额度限制，或是我的注意力有限，不足以同时推进多个工作。我需要先把这些想法记下来，等合适的时候再发给它。

所以我做了双轨记。当前任务继续跑，我按一下快捷键，把想法先记下来，存进 Obsidian，或留成桌面便签，稍后再整理或推进。

“双轨”就是这两条同时进行的线。一条是正在推进的工作，一条是先记下、稍后处理的想法。

<a name="prompt-zh"></a>

## 用星星整理提示词

上面的草稿里有一句很重要的话，“先别动代码”。点一下星星，双轨记就会在原来的输入框或便签里整理全文。下面的示例把这条限制放在开头，再用 Markdown 分开写清现象和排查顺序。

<p align="center">
  <img src="docs/media/optimizer-inline-zh-Hans.png" width="480" alt="原框优化示例，优化稿将 CSV 导出异常分成现象与排查顺序，并保留先不要改代码的要求"><br>
  <em>模拟回复示例，实际措辞由所选模型生成。</em>
</p>

1. **首次设置**　点快捷输入框或便签上的星星，进入 **设置 → 提示词**。选择 OpenAI、DeepSeek、Kimi、通义千问、智谱 GLM 或豆包，填入自己的 API Key，确认模型 ID 和思考等级，点 **保存并使用**。保存配置时不会发送请求。
2. **整理全文**　回到原窗口点星星。即使只选中一小段，也会把**当前窗口的全文**和[编辑规则](src/Resources/PromptOptimizer.md)发给选定的服务商。模型的任务是改写提示词。简短请求可以保留原样，复杂请求可用 Markdown 梳理目标、约束和核对方法。
3. **保留或撤销**　等待时点一下进度图标就能取消，继续打字也会取消并保留新输入。完成后可直接复制全文。按 **⌘Z** 还原原文，按 **⇧⌘Z** 重做。

从 1.9.3 起，**思考等级**随模型 ID 变化。支持低档的模型初次选低。双轨记按服务商和模型分别保存选择，切回来会恢复上次保存的档位。无法识别的 ID 使用模型默认设置。

想先对照两个版本，可以在 **设置 → 提示词 → 优化结果** 勾选 **替换前在新窗口预览**，立即生效。在[预览窗口](docs/media/optimizer-preview-zh-Hans.png)可以切换原文和优化稿，单独复制优化稿，或确认后替换原文。

日常速记、保存、便签和复制在本机完成，无需 API Key。密钥按服务商保存在这台 Mac 的钥匙串中。使用星星前请去掉敏感信息，API 费用与数据保留取决于服务商。Obsidian 同步和输入法的语音服务由它们各自控制。

<details>
<summary>查看提示词设置和预览开关</summary>

<p align="center">
  <img src="docs/media/optimizer-effort-zh-Hans.png" width="560" alt="提示词设置。优化结果中的替换前在新窗口预览默认未勾选。">
</p>

</details>

[优化原则与改写实例](docs/PROMPT_OPTIMIZATION.md) · [隐私说明](SECURITY.md)

## 快捷输入与桌面便签

| 想做什么 | 怎么做 |
| --- | --- |
| 随手记一句 | 按 **⌃⇧Space** 或左键点菜单栏图标。沿用当前输入法，也能用它的语音输入。 |
| 直接新建便签 | 按 **⌃⇧K**，原快捷框的草稿会保留。可以同时打开多张便签。 |
| 把草稿留在桌面 | 点图钉。拖动左上圆点移动便签，拖动右下角调整大小。内容、位置、尺寸和置顶状态自动保存。 |
| 发给其他应用 | 点右上角两张叠放的纸，复制当前窗口的完整 Markdown 原文。只想复制选区时按 **⌘C**。 |
| 存进笔记库 | 快捷框按 **回车** 或点软盘。便签按 **⌘↩** 另存，原便签保留。关闭便签时也可以选择另存。 |

重启后，贴着屏幕边缘的便签也会回到原位。断开显示器后，如果拖动点完全离屏，便签会暂时移到可见区域。只要没移动或缩放它，接回显示器再打开双轨记，仍会按原位置恢复。

## 用 Markdown 做待办清单

<p align="center">
  <img src="docs/media/optimizer-sticky-dark.png" width="420" alt="桌面便签里的周末清单，第一项已勾选">
</p>

在任一窗口输入 `- [ ] 买牛奶`，或选中几行按 **⌘L** 转成清单。点击方框或在待办行按 **⌘L** 切换完成状态。按 **⌘Z** 撤销。换行会续写下一项，在空待办上换行会结束清单。

标题、粗体、斜体、删除线、代码、引用、列表和链接会随输入显示样式。右键选择 **显示 Markdown 原文** 可编辑全部标记。勾选会写入 `- [x]`。另存的文件保留当时的内容，之后勾选便签不会改动旧文件。

## 开始使用

<a name="build-mac"></a>

**从源码构建**　准备好 clang、macOS 26 或更新的 SDK 和 Python 3。[下载当前源码](https://github.com/SinyveZ/2ndJot/archive/refs/heads/main.zip)并解压，在项目根目录运行以下命令。更多细节见[构建说明](docs/DEVELOPMENT.md)。

```sh
./build.sh
open /private/tmp/YinSu-build/2ndJot.app
```

**使用已发布的 v1.6.0**　适用于 Apple Silicon Mac，最低系统版本为 macOS 13。解压后将 `2ndJot.app` 放入“应用程序”文件夹。安装包尚未经过 Apple 公证，首次打开若被 macOS 拦截，可参考 [Apple 官方说明](https://support.apple.com/zh-cn/102445)。

[下载 v1.6.0](https://github.com/SinyveZ/2ndJot/releases/download/v1.6.0/2ndJot-1.6.0-arm64.zip) · [v1.6.0 源码包](https://github.com/SinyveZ/2ndJot/releases/download/v1.6.0/2ndJot-1.6.0-source.zip) · [SHA-256 校验值](https://github.com/SinyveZ/2ndJot/releases/download/v1.6.0/2ndJot-1.6.0-SHA256SUMS.txt) · [发布说明](https://github.com/SinyveZ/2ndJot/releases/tag/v1.6.0)

**第一次打开**　右键点菜单栏图标，在 **设置 → 通用 → 保存位置** 选择 Obsidian 库或库内文件夹。只用便签可以跳过这一步。按 **⌃⇧Space** 打开快捷框，按 **Esc** 或再按一次快捷键退出。

- 快捷框默认回车保存、Shift + 回车换行。在 **设置 → 通用** 可互换这两个操作。便签始终用回车换行。
- 两组全局快捷键都可以改。录制便签快捷键时按 Delete 可以停用它。输入框和便签的玻璃外观可以分别设置。
- 界面默认跟随系统。在 **设置 → 通用 → 界面语言** 随时切换简体中文或 English，无需重启。

## 反馈与贡献

欢迎在 [Issues](https://github.com/SinyveZ/2ndJot/issues) 分享使用感受或反馈问题。提交修改前请阅读[贡献指南](CONTRIBUTING.md)。

[MIT 许可证](LICENSE)

---

<a name="english"></a>

# 2ndJot · 双轨记

**Stay on track. Jot it down.**

[简体中文](#chinese) · [Changelog](CHANGELOG.md) · [Contributing](CONTRIBUTING.md)

2ndJot is a macOS menu bar app for quick notes. When your AI coding tool is still working and you already have the next prompt in mind, press **Control + Shift + Space**. Pin the idea to your desktop or save it to Obsidian. When you’re ready, click the stars to polish the prompt in place, then copy it into your AI tool.

<p align="center">
  <img src="docs/media/optimizer-draft-en.png" width="480" alt="Quick Capture with a dictated request to investigate a CSV export without changing the code. The stars are in the top right."><br>
  <a href="#prompt-en">See how this draft reads after one click ↓</a>
</p>

> **[Source version 1.9.2](https://github.com/SinyveZ/2ndJot/archive/refs/heads/main.zip)** revises prompts in place by default. Press **⌘Z** to undo. It also includes Markdown checklists, Copy All Text and improved sticky note positioning after restart. [Build it on your Mac](#build-en).
>
> **[Download v1.6.0 for Mac](https://github.com/SinyveZ/2ndJot/releases/download/v1.6.0/2ndJot-1.6.0-arm64.zip)** for quick capture, sticky notes and Markdown files. This download predates the features above.

## Why I built 2ndJot

When I’m vibe coding, I’m often thinking ahead while my AI coding tool (the harness) is still working on the current task. Sometimes I think of a change I want to make next. Other times, I get an idea that takes me in a different direction.

I can’t always send those ideas to the AI right away. The tool may still be busy, I may need to watch my usage limits, or I may only be able to focus on one task at a time. I need somewhere to jot down these ideas until it’s a good time to send them.

That’s why I built 2ndJot. While the current task keeps running, I press a shortcut and jot down the idea. I can save it to Obsidian or pin it to my desktop, then sort it out or act on it later.

The Chinese name, 双轨记, refers to those two tracks. One is the work already underway. The other is for ideas I’ve set aside for later.

<a name="prompt-en"></a>

## Polish a prompt

The draft above asks the AI to investigate a CSV export without changing any code. Click the stars to revise the text in the same window or sticky note. In this example, the revision puts that constraint first and uses Markdown to separate the symptoms from the requested steps.

<p align="center">
  <img src="docs/media/optimizer-inline-en.png" width="480" alt="Inline revision showing a CSV export problem and the order of investigation, with the instruction to leave the code unchanged"><br>
  <em>Simulated response. Your chosen model supplies the actual wording.</em>
</p>

1. **Set up a provider.** Click the stars in Quick Capture or a sticky note to open **Settings → Prompts**. Pick OpenAI, DeepSeek, Kimi, Qwen, GLM or Doubao. Enter your own API key, check the model ID and reasoning level, then click **Save & Use**. Saving sends no request.
2. **Polish the draft.** Back in the editor, click the stars to send **the entire current window’s text**, even with a selection, and the [editing rules](src/Resources/PromptOptimizer.md) to your provider. The rules ask the model to edit the prompt. Short requests can stay as written. Longer ones can use Markdown to clarify goals, constraints and how to check the result.
3. **Keep or undo the revision.** Click the spinner to cancel. Editing the draft while you wait also cancels the revision and keeps your changes. Once the revision appears, copy all text, press **⌘Z** to undo or **⇧⌘Z** to redo.

In 1.9.3 and later, the **Reasoning** menu updates as you edit the model ID. It starts at Low when available. Each provider and model pair remembers its own setting. Unrecognized IDs use the model default.

To compare both versions first, go to **Settings → Prompts → Revised prompt** and select **Preview in a separate window before replacing**. The change takes effect immediately. In the [preview window](docs/media/optimizer-preview-en.png), you can switch between versions, copy the revision or replace the original.

Capturing, saving and copying notes work locally without an API key. Keys are stored separately in this Mac’s Keychain. Remove sensitive information before clicking the stars. Your provider handles API billing and data retention. Obsidian manages its own sync, and your input method handles any dictation service it provides.

<details>
<summary>View prompt settings and the preview option</summary>

<p align="center">
  <img src="docs/media/optimizer-effort-en.png" width="560" alt="Prompt settings with Preview in a separate window before replacing unchecked by default.">
</p>

</details>

[Editing principles and examples in Chinese](docs/PROMPT_OPTIMIZATION.md) · [Privacy](SECURITY.md)

## Quick Capture and desktop sticky notes

| What you want to do | How to do it |
| --- | --- |
| Jot down an idea | Press **Control + Shift + Space** or left-click the menu bar icon. Keep using your usual input method, including any voice input it offers. |
| Start a new sticky note | Press **Control + Shift + K**. Your Quick Capture draft stays intact. You can keep multiple sticky notes open at once. |
| Pin a draft | Click the pin. Drag the upper left circle to move the note or the lower right corner to resize it. Text, position, size and window level are saved automatically. |
| Copy to another app | Click the two overlapping pages to copy the full Markdown source. To copy just the selection, press **⌘C**. |
| Save to your vault | Press **Return** or click the floppy disk in Quick Capture. In a sticky note, **⌘↩** saves a copy and leaves the note open. You can also save a copy when closing it. |

Sticky notes reopen where you left them, even along the Dock. If a disconnected display leaves the drag handle offscreen, the note temporarily appears on a connected display. Leave its size and position unchanged to recover the original placement the next time you launch with that display connected.

## Make a Markdown checklist

<p align="center">
  <img src="docs/media/optimizer-sticky-light.png" width="420" alt="Weekend checklist in a sticky note with the first item checked">
</p>

Type `- [ ] Buy milk` in either editor, or select several lines and press **⌘L** to make a checklist. Click a box or press **⌘L** on a task to toggle it. Press **⌘Z** to undo. A new line continues the list. A new line on an empty task ends it.

Both editors style headings, bold, italics, strikethrough, code, quotes, lists and links as you type. Right-click and choose **Show Markdown Source** to edit every marker. Completed tasks use `- [x]`. Each saved file is a snapshot. Checking a task later only updates the sticky note.

## Getting started

<a name="build-en"></a>

**Build from source** with clang, a macOS 26 or newer SDK and Python 3. [Download the current source](https://github.com/SinyveZ/2ndJot/archive/refs/heads/main.zip), unzip it and run these commands in the project directory. See the [build instructions](docs/DEVELOPMENT.md) for details.

```sh
./build.sh
open /private/tmp/YinSu-build/2ndJot.app
```

<a name="compatibility-and-first-launch"></a>

**Install the published v1.6.0** on an Apple Silicon Mac running macOS 13 or later. Unzip the package and move `2ndJot.app` to Applications. Apple has not notarized the package. If macOS blocks it on first launch, see [Apple’s instructions](https://support.apple.com/en-us/102445).

[Download v1.6.0](https://github.com/SinyveZ/2ndJot/releases/download/v1.6.0/2ndJot-1.6.0-arm64.zip) · [v1.6.0 source ZIP](https://github.com/SinyveZ/2ndJot/releases/download/v1.6.0/2ndJot-1.6.0-source.zip) · [SHA-256 checksums](https://github.com/SinyveZ/2ndJot/releases/download/v1.6.0/2ndJot-1.6.0-SHA256SUMS.txt) · [Release notes](https://github.com/SinyveZ/2ndJot/releases/tag/v1.6.0)

**On first launch**, right-click the menu bar icon and choose an Obsidian vault or a folder inside it in **Settings → General → Save Location**. Skip this step if you only need sticky notes. Press **Control + Shift + Space** to open Quick Capture. Press **Esc** or the shortcut again to close it.

- In Quick Capture, Return saves and Shift + Return adds a line by default. Swap these actions in **Settings → General**. Return always adds a line in sticky notes.
- Both global shortcuts are customizable. Press Delete while recording the sticky note shortcut to disable it. Quick Capture and sticky notes have separate glass settings.
- 2ndJot follows the system language by default. Switch between English and Simplified Chinese in **Settings → General → App language** without restarting.

## Feedback and contributions

Share feedback or report a problem in [Issues](https://github.com/SinyveZ/2ndJot/issues). Please read the [contribution guide](CONTRIBUTING.md) before submitting changes.

[MIT License](LICENSE)
