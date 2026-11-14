# 可选字体

程序会优先查找本目录下的 `NotoSansSC-Regular.ttf`，然后回退到 Windows
自带的中文字体（微软雅黑、黑体、等线等）。

如果要把程序复制到没有中文字体的环境，可以在此目录放置一个支持中文的
TrueType 字体，例如从 Google Fonts 获取的 Noto Sans SC：

- 文件名：`NotoSansSC-Regular.ttf`
- 字体授权：OFL-1.1

程序不会修改字体文件，只会在运行时读取。
