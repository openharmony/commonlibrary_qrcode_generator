# 二维码与条形码生成器

## 简介

二维码生成器为OpenHarmony系统提供二维码生成能力。二维码是一种经得起市场考验的被广泛使用的编码技术，它具有信息容量大、可靠性高、保密防伪性强的优点。二维码生成器遵循[**ISO/IEC 18004:2015标准**](https://www.iso.org/obp/ui/es/#iso:std:iso-iec:18004:ed-3:v1:en)实现，支持Version 1到Version 40的二维码生成，并提供了灵活的错误纠正等级选择。

本部件同时提供Code 128条形码生成能力，遵循[**ISO/IEC 15417标准**](https://www.iso.org/standard/62005.html)实现，可将文本字符串编码为一维模块序列，供上层UI自行渲染。

-   **编码模式支持：** 二维码生成器支持数字模式（Numeric）、字母数字模式（Alphanumeric）和字节模式（Byte），能够满足不同场景下的数据编码需求。
-   **错误纠正能力：** 根据纠错等级的不同，可以在二维码25%到30%的码字被遮挡的情况下成功解码，保证了二维码在部分损坏时仍能被正常扫描。
-   **内存管理：** 提供自定义内存分配钩子，允许开发者注入自己的内存管理函数，便于在嵌入式设备中进行内存优化。
-   **形态支持：** 支持standard、mini、small三种形态。其中standard形态使用场景为QRCode控件，mini形态使用场景为UIQrcode控件，small形态暂无控件使用。
-   **条形码支持：** Code 128条形码生成器支持A、B、C三种字符集，自动选择最短编码，并将GS1-128的`[FNC1]`..`[FNC4]`标记折叠为对应的单字节FNC字符。输出为裸模块序列，不含静区、不含像素数据，模块宽度、高度、前景色和背景色由调用方决定。

## 系统架构图

**图 1**  二维码生成器架构图

![](figures/zh-cn_qrcode_generator.png "二维码生成器架构图")

-   **对外接口层：** 提供二维码与Code 128条形码生成的内部API接口，包括图像编码、内存管理和返回给定坐标的颜色（浅色为false、深色为true）。

-   **数据编码：** 对输入字符码流信息进行解析编码，包括字符串解析、版本选择、数据分段、组装编码、RS纠错编码、掩码选择模块。

-   **条形码编码：** 对输入字符串做预处理（丢弃空格、折叠`[FNC1]`..`[FNC4]`），在A/B/C三种字符集上通过动态规划求出最短Code 128码字序列，再将每个码字展开为11位模式，追加MOD 103校验和与13位停止符。


## 目录

```
/commonlibrary/qrcode_generator
├── interfaces/kits/qrcode_generator.h    # 二维码与条形码生成器对外接口
├── interfaces/innerkits/                 # 二维码生成器内部头文件
│       ├── qrcode_inner.h                # 内部数据结构定义
│       ├── qrcode_version.h              # 版本选择
│       ├── qrcode_stream.h               # 组装编码
│       ├── qrcode_rscode.h               # RS纠错编码
│       ├── qrcode_mask.h                 # 掩码选择
│       ├── qrcode_item.h                 # 数据分段
│       └── qrcode_list.h                 # 链表操作
├── frameworks/                           # 核心实现代码
│       ├── qrcode_generator.cpp          # 二维码生成器主入口
│       ├── barcode_generator.cpp         # Code 128条形码生成器主入口
│       ├── qrcode_version.cpp            # 版本选择
│       ├── qrcode_string.cpp             # 字符串解析
│       ├── qrcode_stream.cpp             # 组装编码
│       ├── qrcode_rscode.cpp             # RS纠错编码
│       ├── qrcode_mask.cpp               # 掩码选择
│       └── qrcode_item.cpp               # 数据分段
├── test/unittest/common/                 # 单元测试代码
│       ├── barcode_generator_test.cpp    # Code 128条形码测试
│       ├── qrcode_generator_test.cpp
│       ├── qrcode_version_test.cpp
│       ├── qrcode_stream_test.cpp
│       ├── qrcode_item_test.cpp
│       ├── qrcode_mask_test.cpp
│       └── qrcode_rscode_test.cpp
├── figures/                              # README使用的架构图
├── BUILD.gn                              # 构建目标（qrcodegen）
├── LICENSE                               # Apache License 2.0许可证文本
├── README.md / README_zh.md              # 英文/中文文档
├── bundle.json                           # 部件元数据（Apache-2.0）
└── OAT.xml                               # 开源审计配置
```

## 约束

- 输入文本长度受版本和纠错等级限制，实际可用长度由运行时计算得出。例如：在H级别纠错下，输入字符码不得超过Version 40的最大数据容量（约1852字节），超出此长度将无法生成二维码。
- 输入字符码流后，二维码生成器会自动选择最小能包含数据的Version进行编码，Version为40时最大尺寸为177×177像素（px）。
- 仅支持正方形二维码输出，不支持其他形状（如矩形、圆形等）。
- 使用字节模式时，默认使用UTF-8编码。
- 条形码的预处理后载荷（去除空格、`[FNC1]`..`[FNC4]`各折叠为1字节）不得超过64字节，超出此长度将无法生成条形码。
- 条形码生成器支持ASCII 0x01..0x7F，0x00用于终止输入字符串。大于等于0x80的字节（例如UTF-8文本）无法用Code 128表示，编码器将返回`NULL`。控制字符0x01..0x1F使用字符集A编码。
- 条形码生成器仅输出模块序列，不添加静区，也不产生像素数据和颜色。调用方需在两侧各预留至少10个模块宽的静区，并将每个模块放大到所需的像素宽度；前景色和背景色由调用方决定。
- 条形码为一维码，仅暴露水平方向的模块下标，调用方按请求的高度纵向铺满渲染。
- 空字符串返回`NULL`；预处理后为空的字符串（例如全空格）会生成宽度为35的合法空载荷符号。

## 编译构建

根据不同的目标平台，使用以下命令进行编译：

**编译32位ARM系统qrcode部件**

```bash
./build.sh --product-name {product_name} --ccache --build-target qrcode_generator
```

> **说明：**
> `{product_name}` 为当前支持的平台名称，例如 `rk3568`。

## 说明

本部件提供公共接口，供系统组件或应用调用以生成二维码和Code 128条形码。

### 数据结构说明

#### BarcodeImage

`BarcodeImage` 是条形码生成函数的返回结构，定义如下：

```c
typedef struct {
    uint32_t width;  /* 模块数（条+空） */
    uint8_t *data;   /* 模块数据，1表示条，0表示空，长度为width字节 */
} BarcodeImage;
```

| 字段 | 类型 | 说明 |
|------|------|------|
| width | uint32_t | 条形码的模块数（条+空），最小为35 |
| data | uint8_t* | 模块数据缓冲区指针，长度恰为 `width` 字节 |

**注意事项：**
- 每个字节代表一个模块，`1` 表示条，`0` 表示空
- 缓冲区不含静区，首模块为起始符，末尾模块属于停止符
- `width` 最小为35，且 `(width - 13)` 恒为11的整数倍，因为每个符号字符占11个模块，停止符占13个模块
- `data` 长度恰为 `width` 字节；`data` 分配的内存必须通过调用 `BarcodeImageFree()` 释放，该函数同时释放 `BarcodeImage` 结构体本身
- 生成器无全局可变状态；在可选的内存钩子初始化完成后，`BarcodeImageEncodeString()` 可安全地被多个线程并发调用

#### QrcodeImage

`QrcodeImage` 是二维码生成函数的返回结构，定义如下：

```c
typedef struct {
    int32_t version;
    uint32_t width;
    uint8_t *data;
} QrcodeImage;
```

| 字段 | 类型 | 说明 |
|------|------|------|
| version | int32_t | 实际使用的二维码版本，范围1~40（根据输入数据自动选择） |
| width | uint32_t | 生成的二维码图像宽度，单位为像素（px） |
| data | uint8_t* | 图像像素数据缓冲区的指针 |

**注意事项：**
- `data` 缓冲区大小等于 `width * width` 字节
- 每个字节代表一个像素值（0表示白色，非零表示黑色）
- `data` 分配的内存必须通过调用 `QrcodeImageFree()` 释放

### 接口说明

<table><thead align="left"><tr id="row1"><th class="cellrowborder" valign="top" width="50.22%" id="mcps1.1.3.1.1"><p id="p1"><a name="p1"></a><a name="p1"></a>接口名</p>
</th>
<th class="cellrowborder" valign="top" width="49.78%" id="mcps1.1.3.1.2"><p id="p2"><a name="p2"></a><a name="p2"></a>说明</p>
</th>
</tr>
</thead>
<tbody><tr id="row2"><td class="cellrowborder" valign="top" width="50.22%" headers="mcps1.1.3.1.1 "><p id="p3"><a name="p3"></a><a name="p3"></a>QrcodeImage *QrcodeImageEncodeString(const char *text, QRCODE_ECC qrEcc)</p>
</td>
<td class="cellrowborder" valign="top" width="49.78%" headers="mcps1.1.3.1.2 "><p id="p4"><a name="p4"></a><a name="p4"></a>对字符串码流进行编码，输出二维码数据</p>
</td>
</tr>
<tr id="row3"><td class="cellrowborder" valign="top" width="50.22%" headers="mcps1.1.3.1.1 "><p id="p5"><a name="p5"></a><a name="p5"></a>bool QrcodeGetModule(const QrcodeImage *qrCode, int32_t xPos, int32_t yPos)</p>
</td>
<td class="cellrowborder" valign="top" width="49.78%" headers="mcps1.1.3.1.2 "><p id="p6"><a name="p6"></a><a name="p6"></a>返回给定坐标处模块（像素）的颜色，浅色为 false，深色为 true。左上角坐标为 (x=0, y=0)。如果给定坐标超出范围，则返回 false（浅色）</p>
</td>
</tr>
<tr id="row4"><td class="cellrowborder" valign="top" width="50.22%" headers="mcps1.1.3.1.1 "><p id="p7"><a name="p7"></a><a name="p7"></a>void QrcodeImageFree(QrcodeImage *qrImage)</p>
</td>
<td class="cellrowborder" valign="top" width="49.78%" headers="mcps1.1.3.1.2 "><p id="p8"><a name="p8"></a><a name="p8"></a>释放二维码数据内存</p>
</td>
</tr>
<tr id="row5"><td class="cellrowborder" valign="top" width="50.22%" headers="mcps1.1.3.1.1 "><p id="p9"><a name="p9"></a><a name="p9"></a>void QrcodeMemInitHooks(const QrcodeMemHooks *hooks)</p>
</td>
<td class="cellrowborder" valign="top" width="49.78%" headers="mcps1.1.3.1.2 "><p id="p10"><a name="p10"></a><a name="p10"></a>初始化自定义内存分配钩子，二维码与条形码生成器共用该钩子</p>
</td>
</tr>
<tr id="row6"><td class="cellrowborder" valign="top" width="50.22%" headers="mcps1.1.3.1.1 "><p id="p11"><a name="p11"></a><a name="p11"></a>BarcodeImage *BarcodeImageEncodeString(const char *text)</p>
</td>
<td class="cellrowborder" valign="top" width="49.78%" headers="mcps1.1.3.1.2 "><p id="p12"><a name="p12"></a><a name="p12"></a>将字符串编码为Code 128条形码模块序列。`[FNC1]`..`[FNC4]` 会折叠为对应的单字节FNC字符，空格会被丢弃，预处理后载荷不得超过64字节。支持ASCII 0x01..0x7F，0x00用于终止输入；大于等于0x80的字节将导致返回NULL。失败返回NULL</p>
</td>
</tr>
<tr id="row7"><td class="cellrowborder" valign="top" width="50.22%" headers="mcps1.1.3.1.1 "><p id="p13"><a name="p13"></a><a name="p13"></a>bool BarcodeGetModule(const BarcodeImage *barcode, uint32_t xPos)</p>
</td>
<td class="cellrowborder" valign="top" width="49.78%" headers="mcps1.1.3.1.2 "><p id="p14"><a name="p14"></a><a name="p14"></a>返回给定水平下标处模块的颜色，空为false，条为true。下标越界时返回false（空）</p>
</td>
</tr>
<tr id="row8"><td class="cellrowborder" valign="top" width="50.22%" headers="mcps1.1.3.1.1 "><p id="p15"><a name="p15"></a><a name="p15"></a>void BarcodeImageFree(BarcodeImage *barcode)</p>
</td>
<td class="cellrowborder" valign="top" width="49.78%" headers="mcps1.1.3.1.2 "><p id="p16"><a name="p16"></a><a name="p16"></a>释放条形码数据内存</p>
</td>
</tr>
</tbody>
</table>

#### 纠错等级说明

<table><thead align="left"><tr id="row5555555555555"><th class="cellrowborder" valign="top" width="20%" id="mcps1.1.3.2.1"><p id="p1111111111112"><a name="p1111111111112"></a><a name="p1111111111112"></a>等级</p>
</th>
<th class="cellrowborder" valign="top" width="20%" id="mcps1.1.3.2.2"><p id="p2222222222223"><a name="p2222222222223"></a><a name="p2222222222223"></a>枚举值</p>
</th>
<th class="cellrowborder" valign="top" width="20%" id="mcps1.1.3.2.3"><p id="p3333333333334"><a name="p3333333333334"></a><a name="p3333333333334"></a>纠错能力</p>
</th>
<th class="cellrowborder" valign="top" width="40%" id="mcps1.1.3.2.4"><p id="p4444444444445"><a name="p4444444444445"></a><a name="p4444444444445"></a>适用场景</p>
</th>
</tr>
</thead>
<tbody><tr id="row6666666666666"><td class="cellrowborder" valign="top" width="20%" headers="mcps1.1.3.2.1 "><p id="p7777777777778"><a name="p7777777777778"></a><a name="p7777777777778"></a>M（中等）</p>
</td>
<td class="cellrowborder" valign="top" width="20%" headers="mcps1.1.3.2.2 "><p id="p8888888888889"><a name="p8888888888889"></a><a name="p8888888888889"></a>QRCODE_ECC_MEDIUM</p>
</td>
<td class="cellrowborder" valign="top" width="20%" headers="mcps1.1.3.2.3 "><p id="p9999999999999"><a name="p9999999999999"></a><a name="p9999999999999"></a>约15%</p>
</td>
<td class="cellrowborder" valign="top" width="40%" headers="mcps1.1.3.2.4 "><p id="p1010101010101"><a name="p1010101010101"></a><a name="p1010101010101"></a>通用场景，兼顾容量与纠错</p>
</td>
</tr>
<tr id="row7777777777777"><td class="cellrowborder" valign="top" width="20%" headers="mcps1.1.3.2.1 "><p id="p1111111111113"><a name="p1111111111113"></a><a name="p1111111111113"></a>H（高级）</p>
</td>
<td class="cellrowborder" valign="top" width="20%" headers="mcps1.1.3.2.2 "><p id="p2222222222224"><a name="p2222222222224"></a><a name="p2222222222224"></a>QRCODE_ECC_HIGH</p>
</td>
<td class="cellrowborder" valign="top" width="20%" headers="mcps1.1.3.2.3 "><p id="p3333333333335"><a name="p3333333333335"></a><a name="p3333333333335"></a>约30%</p>
</td>
<td class="cellrowborder" valign="top" width="40%" headers="mcps1.1.3.2.4 "><p id="p4444444444446"><a name="p4444444444446"></a><a name="p4444444444446"></a>高可靠性需求场景（工业、医疗等）</p>
</td>
</tr>
</tbody>
</table>

**说明：**
- 纠错等级越高，可恢复的损坏比例越大，但可用数据容量相应减少。
- 纠错算法采用 Reed-Solomon（RS）码实现。


### 使用说明

调用二维码生成器接口，将文本编码为二维码图像：

```
QrcodeImage *qrImage = QrcodeImageEncodeString("https://openharmony.cn", QRCODE_ECC_MEDIUM);
if (qrImage != NULL) {
    // 使用 qrImage->data 生成二维码图像
    // qrImage->width 为图像宽度
    // qrImage->version 为实际使用的二维码版本
    // qrImage数据使用完成后需要主动释放
    QrcodeImageFree(qrImage);
}
```

如需自定义内存分配：

```
QrcodeMemHooks hooks = {
    .mallocFunc = myMalloc,
    .freeFunc = myFree
};
QrcodeMemInitHooks(&hooks);
```

### 条形码输入规则

| 输入 | 行为 |
|------|------|
| ASCII 0x21..0x7F | 在A/B/C字符集中选择最短的方式编码 |
| ASCII 0x01..0x1F | 使用字符集A编码 |
| `[FNC1]`..`[FNC4]` | 折叠为单字节字符0xF1..0xF4 |
| 字面量0xF1..0xF4 | 作为FNC字符接受 |
| 空格（0x20） | 编码前丢弃 |
| 大于等于0x80的字节（例如UTF-8） | 无法表示，函数返回`NULL` |
| 空字符串 | 返回`NULL` |
| 预处理后为空的字符串 | 生成宽度为35的合法空载荷符号 |
| 预处理后超过64字节 | 返回`NULL` |

编码器在A、B、C三种字符集上做动态规划，选择使符号最短的起始符和切换符，因此连续数字会按每码字两位打包，连续字母使用字符集B。

### 条形码输出约束

- `width >= 35`。
- `(width - 13) % 11 == 0`；每个符号字符占11个模块，停止符占13个模块。
- `data` 恰有 `width` 字节，每个字节为0（空）或1（条）。
- 不含静区；首模块为起始符，末尾模块属于停止符。

### 条形码使用说明

调用条形码生成器接口，将文本编码为Code 128模块序列：

```
BarcodeImage *barcode = BarcodeImageEncodeString("12345678");
if (barcode != NULL) {
    // barcode->width 为模块数
    // barcode->data[x] 为1表示条、0表示空
    // 按所需像素宽度和完整高度渲染每个模块
    BarcodeImageFree(barcode);
}
```

通过接口逐个查询模块，而无需直接读取缓冲区：

```
if (barcode != NULL) {
    for (uint32_t x = 0; x < barcode->width; x++) {
        bool isBar = BarcodeGetModule(barcode, x);
        // 在第x列绘制该模块
    }
}
```

将模块渲染到RGB565缓冲区，宽度向下取整到模块数的整数倍（与旧实现一致）：

```
uint32_t dataPixel = targetWidth / barcode->width;   /* 每个模块的像素宽 */
if (dataPixel == 0) {
    /* 目标宽度不足，需放大目标或拒绝请求 */
}
uint32_t alignWidth = barcode->width * dataPixel;
/* 先用背景色填充缓冲区，再绘制条 */
```

GS1-128载荷使用`[FNC1]`标记，也支持`[FNC2]`、`[FNC3]`、`[FNC4]`：

```
BarcodeImage *barcode = BarcodeImageEncodeString("[FNC1]0112345678");
```

### 渲染与颜色

库只返回模块序列，每个模块如何变成像素、前景色（条色）和背景色都由调用方决定：

```
/* 前景色：条的颜色；背景色：静区和空模块的颜色。 */
uint32_t barColor = 0x000000;   /* RGB888 黑色 */
uint32_t bgColor  = 0xFFFFFF;   /* RGB888 白色 */

/* 1. 用 bgColor 填充整个目标矩形。 */
/* 2. 对每个模块 x，若 BarcodeGetModule(barcode, x) 为 true，
 *    则用 barColor 绘制该模块宽度、目标高度的整列。 */
/* 3. 两侧各预留至少10个模块宽的 bgColor 作为静区。 */
```

条形码是一维码：每个模块都使用完整的目标高度。库本身没有alpha通道；如需透明背景，需由上层UI自行处理。

### 错误处理

| 场景 | 返回值 |
|------|------|
| `text == NULL` | `NULL` |
| `text[0] == '\0'` | `NULL` |
| 预处理后载荷超过64字节 | `NULL` |
| 存在大于等于0x80的字节 | `NULL` |
| 内存分配失败 | `NULL` |
| 成功 | 合法的`BarcodeImage`，使用`BarcodeImageFree()`释放 |

`BarcodeGetModule()` 在条形码指针为`NULL`、`data`为`NULL`、宽度为0或下标越界时返回`false`。`BarcodeImageFree()` 接受`NULL`以及`data`为`NULL`的条形码。

**说明：**
- 条形码生成器不添加静区，渲染时需在两侧各预留至少10个模块宽
- 条形码生成器与二维码生成器共用内存钩子，`QrcodeMemInitHooks()` 只需调用一次
- 条形码生成器无全局可变状态；在可选的内存钩子初始化完成后，支持多线程并发调用
- Code 128符号码表由**ISO/IEC 15417**标准定义，属于事实性编码表，并非复制自第三方实现
- 颜色属于渲染层职责：库只暴露模块值，`arkui_ui_lite` 中的 `UIQrcode` 组件负责把条和空映射为 `qrColor` 与 `backgroundColor`

## 相关仓

- [third_party_bounds_checking_function](https://gitcode.com/openharmony/third_party_bounds_checking_function)
- [arkui_ui_lite](https://gitcode.com/openharmony/arkui_ui_lite)
- [arkui_ace_engine](https://gitcode.com/openharmony/arkui_ace_engine)