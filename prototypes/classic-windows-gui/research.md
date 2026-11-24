# Windows 95・98・2000のクラシックGUIとHiDPI

2026年11月19日

[操作できる見本](index.html)は、独自のシーケンサー「Stepfield Sequencer」に3世代の外観を適用する。カラーパレット、書体候補、枠、部品の状態を切り替えて比べられる。調査の対象はデスクトップアプリ内の操作部品と、そのmacOSでの描画方法。

## 1. 資料から確認できること

| 資料 | 抽出した情報 | 使い方 |
| --- | --- | --- |
| [Microsoft, The Windows Interface Guidelines, 1995](https://www.ics.uci.edu/~kobsa/courses/ICS104/course-notes/Microsoft_WindowsGuidelines.pdf) | 第5章の選択・ドラッグ・プロパティ、第7章のウィンドウ、第8章のメニューとコントロール、第13章の視覚設計。第13章の目次では基本枠・ボタン・入力欄・ステータス欄を別々に扱う。 | Windows 95期の形状と操作状態の基準。PDFは大学が公開する当時のMicrosoft資料の収録版。 |
| [Microsoft, The Microsoft Windows User Experience, Visual Design](https://learn.microsoft.com/en-us/previous-versions/ms997612(v=msdn.10)) | [枠と状態](https://learn.microsoft.com/en-us/previous-versions/ms997615(v=msdn.10))、[文字](https://learn.microsoft.com/en-us/previous-versions/ms997617(v=msdn.10))、[レイアウト](https://learn.microsoft.com/en-us/previous-versions/ms997619(v=msdn.10))、[画像](https://learn.microsoft.com/en-us/previous-versions/ms997621(v=msdn.10))。 | Windows 98・2000期の設計例。章8のメニュー／ツールバーと章9のプロパティは[同資料の2001年収録PDF](https://blog-geofcrowl-static-images.s3.us-east-1.amazonaws.com/2020-02-17-collection-higs/MS-Windows-User-Experience-2001.pdf)でも参照できる。 |
| Microsoft Win32 SDK | [GetSysColor](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getsyscolor)は色の役割、[GetSystemMetrics](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getsystemmetrics)はキャプション・枠・スクロールバーの寸法、[NONCLIENTMETRICS](https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-nonclientmetricsw)はキャプション・メニュー等の寸法と書体を定義する。 | 取得する項目を決める基準。現行のAPIページにあるサポート欄には現在の文書の対象範囲が反映される。 |
| [GUIdebook, Display Propertiesの画面採取](https://guidebookgallery.org/screenshots/appearance/) | Windows 95、98、98 SE、2000 ProfessionalのAppearanceタブ。色の採取結果は下表。 | 各公開画像の造形と画素値を確認する資料。撮影時の設定のうち画像に記録されていない項目は実機で照合する。 |
| リポジトリの観測記録 | [Viewメニューの撮影条件と操作](../../legacy/windows/docs/analysis/original-gui/ui-01-view-toolbars.md)、[Segment作成と横スクロール](../../legacy/windows/docs/analysis/original-gui/seg-01-creation.md)、[Infoの操作](../../legacy/windows/docs/analysis/original-gui/seg-10-info-keyboard.md)。 | Producer 5.3.0.900のアプリ固有部品に使う記録。代表画像はWindows 11上の原版で、Segmentの記録では96 DPI。OS別の歴史的配色は別途採取する。 |
| [Apple, High Resolution Guidelines for OS X](https://developer.apple.com/library/archive/documentation/GraphicsAnimation/Conceptual/HighResolutionOSX/Explained/Explained.html) | 論理座標とバッキングピクセル、スケール変更、矩形の境界合わせ。 | macOSで表示密度とUIの大きさを個別に扱う基準。[高解像度に対応するAPI](https://developer.apple.com/library/archive/documentation/GraphicsAnimation/Conceptual/HighResolutionOSX/APIs/APIs.html) |

### 世代差とプリセット

灰色の面、角のある二重枠、凹んだ入力欄、濃色の選択色、小さな図柄、短いメニュー行が各世代にまたがる。差が出やすいのは、タイトルの単色／二色、灰色の温度、書体の字幅とベースライン、ツールボタンの平坦／凸、フォーカス・無効・オンの描き分け。OSの版に加え、配色スキーム、画面の色深度、フォント設定、アプリが使うコントロールの種類とバージョンを記録する。フラットな外観は `TBSTYLE_FLAT` という選択で、Microsoftの資料ではComCtl32 4.70で導入された。95にも更新を入れた環境があり、世代ボタンとライブラリの能力は別に扱う。[Common Control Versions](https://learn.microsoft.com/en-us/windows/win32/controls/common-control-versions) · [Toolbar Control and Button Styles](https://learn.microsoft.com/ja-jp/windows/win32/controls/toolbar-control-and-button-styles)

| プリセット | 部品の面／選択色 | アクティブなタイトル | 書体候補 | 見本で採ったボタン |
| --- | --- | --- | --- | --- |
| 95 | `#C0C0C0` ／ `#000080` | `#000080` の単色 | MS Sans Serif系 | 通常時も凸 |
| 98 | `#C0C0C0` ／ `#000080` | `#000080 → #1084D0` または単色 | MS Sans Serif系 | 平坦、ホバー時に凸 |
| 2000 | `#D4D0C8` ／ `#0A246A` | `#0A246A → #A6CAF0` または単色 | Tahoma系 | 平坦、ホバー時に凸 |

キャプションの右端色とグラデーション有効フラグはWin32のAPI上も独立しており、無効時は左端色だけを使う。非アクティブにも独立した2色がある。見本では98・2000で単色への切替を試せる。2000の時代のSDKには、Windows 98とWindows 2000を対象とする `GradientFill` が収録されている。[GetSysColor](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getsyscolor) · [SystemParametersInfo](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-systemparametersinfow) · [Microsoft Windows GDI, 2000, p. 90](https://www.bitsavers.org/pdf/microsoft/windows_2000/097-0002308_Microsoft_Windows_Volume_3_GDI_2000.pdf)

Appearanceの公開PNGは各404×448 px。ImageMagickで8 bit RGBを読み、左上を原点に `(3,3)` と `(400,3)` でタイトル、 `(220,24)` で面、 `(403,3)` で右端の暗い枠を採取した。RGBの値は当該画像に限った観測値。システム設定の全色、フォントの字形、部品の寸法は条件を固定した実機採取で詰められる。

| 取得元 | タイトル左端 | タイトル右端 | 部品の面 | 最外周の右辺 |
| --- | --- | --- | --- | --- |
| [95のAppearance](https://guidebookgallery.org/pics/gui/settings/appearance/win95-1-1.png) | `#000080` | `#000080` | `#C0C0C0` | `#000000` |
| [98のAppearance](https://guidebookgallery.org/pics/gui/settings/appearance/win98-1-1.png) | `#000080` | `#1084D0` | `#C0C0C0` | `#000000` |
| [98 SEのAppearance](https://guidebookgallery.org/pics/gui/settings/appearance/win98se-1-1.png) | `#000080` | `#1084D0` | `#C0C0C0` | `#000000` |
| [2000 ProfessionalのAppearance](https://guidebookgallery.org/pics/gui/settings/appearance/win2000pro-1-1.png) | `#0A246A` | `#A6CAF0` | `#D4D0C8` | `#404040` |

98・98 SE・2000のサンプルでは `y=3, x=365〜400` が終端色で揃っている。見本はこの1条件に合わせ、タイトル帯の91%から右を終端色にした。選択色・非アクティブ色・枠内の中間色は試作用の値で、ツールバーの世代別割り当ても比較のための選択。

### 書体と密度

- **95／98の系統**では、小さいサイズで手調整されたMS Sans Serifのビットマップが字面と行間を左右する。アウトラインのMicrosoft Sans Serifは互換の字幅を意図した別書体。プラットフォーム資料は98の対象システムフォントをMS Sans Serifとしている。95は当時の書体系統を代表値として採用した。[MS-EMF 製品別の挙動、注35](https://learn.microsoft.com/en-us/openspecs/windows_protocols/ms-emf/f5148c7c-30c5-4d95-bf1b-b449c1f8f53d) · [Microsoft Sans Serifの書体情報](https://learn.microsoft.com/ja/typography/font-list/microsoft-sans-serif)
- **2000の系統**では、当時のガイドが多数のシステムUIにTahoma 8 ptを挙げる。古いダイアログはリソース指定や `MS Shell Dlg` 系のマッピングで別書体になり得る。8 ptはWindowsの96 DPI換算で約10.67 px。見本は11 CSS pxに丸め、95・98ではMS Sans Serif → Microsoft Sans Serif → Arial、2000ではTahoma → Microsoft Sans Serif → Arialの順で、端末上のフォントを参照する。[User Interface Text](https://learn.microsoft.com/en-us/previous-versions/ms997617(v=msdn.10)) · [MS Shell Dlgのマッピング](https://learn.microsoft.com/en-us/windows/win32/Intl/using-ms-shell-dlg-and-ms-shell-dlg-2) · [Tahomaの書体情報](https://learn.microsoft.com/en-us/typography/font-list/tahoma)
- **フォームの寸法**は、Win32ではダイアログ単位（DLU）が起点。横は `端点 × baseX / 4`、縦は `端点 × baseY / 8` を整数に変換する。基準値は当該ダイアログのフォントに依存する。Windows換算用の元フォントの計測と、macOSに配置した後の収まり確認を段階として持つ。例えば基準値6×13 pxの場合、50×14 DLUは約75×23 px。見本の22 pxボタンや23 pxキャプションはこの密度に寄せた概寸。[MapDialogRect](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-mapdialogrect) · [Layout](https://learn.microsoft.com/en-us/previous-versions/ms997619(v=msdn.10))
- **日本語**では、欧文の書体名から外観を決めず、日本語版のテンプレート・フォントマッピング・実際の代替書体を採取する。ラベルの幅、ベースライン、上下の欠け、全角文字と数字が混在する行を確認する。macOSでは実際に使うフォールバックで計測し、入力欄や行の高さを不足分だけ広げる。[Fonts and text metrics](https://learn.microsoft.com/en-us/windows/win32/menurc/fonts-and-font-metrics) · [MS Shell Dlgのマッピング](https://learn.microsoft.com/en-us/windows/win32/Intl/using-ms-shell-dlg-and-ms-shell-dlg-2)

## 2. 忠実に近づけるための部品仕様

画面画像と照合するときは、色を `face / highlight / light / shadow / dark shadow / window / selection` の役割として採取する。Microsoftの枠図では通常の凸枠に、外周の左・上にボタン面、右・下にウィンドウ枠色、内周の左・上にハイライト、右・下に影を置く例がある。凹枠は外周の左・上が影、右・下がハイライト、内周の左・上が枠色、右・下がボタン面。フラット・彫り込み・外凸内凹・ソフトボタンも使い分ける。見本はコントラストが確認しやすいよう、凸枠の左上を外側から白・中間色の順で描く近似を採用した。[Design of Visual Elements](https://learn.microsoft.com/en-us/previous-versions/ms997615(v=msdn.10)) · [DrawEdge](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-drawedge)

| 部品 | 造形を確認する点 | 操作・状態を確認する点 |
| --- | --- | --- |
| ウィンドウ枠／タイトル | 枠の各辺、帯の高さ、開始色と終端色、アイコン基準点、文字ベースライン、最小化等の個々のボタンの間隔 | アクティブ・非アクティブ・無効時の色。子窓の切替時に対象とフォーカスが追従するか |
| メニュー | チェック・項目名・ショートカット・サブメニュー矢印を列で揃える。区切り線、下線、無効文字用のレイヤーを測る | Alt系のアクセスキー、上下移動、Esc、クリック外への移動、チェック済みとフォーカスが同居する状態 |
| ボタン／ツールバー | 通常、ホバー、押下、ラッチ、無効、デフォルト、フォーカスを個別に採寸。押下時の文字や図柄の変位とフォーカス矩形も採取 | マウスを押したまま領域外へ出た場合、Space、Enter、無効時のTab移動、押下とラッチの違い |
| チェック／ラジオ／コンボ | 四角い枠とチェックの重心、丸い枠と点の太さ、白い入力面と凹枠、ドロップ矢印の領域 | ラベルクリック、ラジオ列の矢印、Space、混合値、ポップアップの開閉と選択後の復帰 |
| タブ／グループ枠 | 選択タブがパネル上端とつながる位置、見出しが彫り込み線を分断する幅、パネルと下の確定ボタンの余白 | タブ間を矢印キーで移動。値の保留と確定、取消し、別タブにある無効値の扱い |
| Tree／一覧 | 接続線のパターン、展開記号、アイコンと名前の間隔、選択背景が覆う範囲、選択枠と非アクティブ時の色 | 展開・閉鎖、左右の矢印、選択とフォーカスの関係、F2編集、スクロール後の位置 |
| スクロールバー | 矢印方向、正方形のボタン、チェッカーのトラック、つまみの折れ線、タイムライン端との境界 | 矢印、Page、ドラッグ、両端、スクロール量ゼロ、ホイール。親のスクロールとの調停 |
| タイムライン／ステータス | 小節、拍、分割線、鍵盤、ノート、選択、再生線を別の線種にする。ステータスは浅い凹枠と値の桁揃え | ズーム後も同じ時刻・行を選べるか、横スクロールで編集対象がずれないか、再生線がグリッドと一致するか |

Win32は `DrawFrameControl` でタイトルボタン、スクロール矢印、ボタンやチェック等の描画種別と押下／無効／チェック済みの状態を指定できる。照合ではプリミティブの出力と実コントロールのスクリーンショットを両方採る。ツールバーの当時のガイドには16×16と20×20 pxの図柄の例があり、実物では線が間引かれたり図柄自体がサイズ別に調整される。候補となる図柄は整数座標で起こし、小さな表示でドットのつながりを確認する。見本に入れた図柄はCSSで描いた独自の記号。[DrawFrameControl](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-drawframecontrol) · [Design of Graphic Images](https://learn.microsoft.com/en-us/previous-versions/ms997621(v=msdn.10)) · [Windows User Experience収録PDF、章8](https://blog-geofcrowl-static-images.s3.us-east-1.amazonaws.com/2020-02-17-collection-higs/MS-Windows-User-Experience-2001.pdf)

### 実機またはゲストOSで採取する手順

1. Windows 95の初期版と更新版、98のSEの有無、2000 Professionalのビルドとサービスパックを台帳の項目にする。初回は標準配色、96 DPI、英語、True Colorで揃える。条件を一つずつ変えて日本語、配色、高DPI相当のフォントサイズ、低色深度を追加する。
2. 同じ小さなWin32テストウィンドウに、標準ボタン、編集欄、TreeView、タブ、ツールバー、スクロールバーを配置する。OS設定、DLLのバージョン、パレット、 `DrawEdge` の種類、フォントの実名とメトリクス、クライアント座標での部品矩形を併記する。 `GetSysColor` が返す0は黒と区別がつかないため、未対応色の照合には `GetSysColorBrush` の結果も用いる。[GetSysColor](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getsyscolor) · [Common Control Versions](https://learn.microsoft.com/en-us/windows/win32/controls/common-control-versions)
3. 状態ごとにロスレス画像をゲストの原寸で保存し、メモに直前の入力、選択、フォーカス、座標系、画像寸法を書く。同じ矩形の上・左・右・下をサンプリングし、角のつなぎ方、線幅、文字の基準線、色を採取する。JPEGの既存資料は配置・状態の読取りに使う。
4. 実測の寸法を論理単位の表に移し、色・枠レシピ・文字・アイコンを部品の状態から引く。Producerの場合は、たとえば [Viewメニューのチェック・ラベル・キー列](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-20-view-compact.jpg) と [Timelineの鍵盤・拍線・スクロール](../../legacy/windows/docs/analysis/original-gui/figures/seg-01-29-horizontal-scroll.jpg) に、既存文書の操作記録を添えて照合する。下地のOSの見た目が異なる撮影例でも、アプリの状態遷移は照合できる。

## 3. Retinaと端数倍率の描画

### 論理寸法、表示サイズ、バッキング倍率

- **論理寸法**はレイアウトと入力の共通座標。96 DPIで測った単位を初期の1論理単位に割り当て、macOSのアプリ内ではpointを基準にする。物理サイズは環境で異なるため、96 DPIの1 pxとmacOSの1 ptの対応は基準レイアウト上の判断。
- **UI倍率**は利用者が読める大きさの設定。100%・125%・150%・200%でコンポーネントのレイアウト、入力領域、必要なスクロールを更新する。文字やボタンを含むUIを大きく保てる。
- **バッキング倍率**は論理座標に対する描画面の解像度。Retinaで倍率が2なら、100%の22 ptのボタンは高さ44 backing pxに描画され、配置上は22 pt。125% UIでは同じボタンが27.5 pt相当、描画先では55 px相当になる。座標の変換・現在のスケール取得は描画先のビューに追従させる。[Appleの高解像度モデル](https://developer.apple.com/library/archive/documentation/GraphicsAnimation/Conceptual/HighResolutionOSX/Explained/Explained.html) · [座標変換とピクセル境界合わせ](https://developer.apple.com/library/archive/documentation/GraphicsAnimation/Conceptual/HighResolutionOSX/APIs/APIs.html)

### 描画方法の選択

| 方法 | 見える差 | 使いどころ |
| --- | --- | --- |
| 1×の画像を最近傍で拡大 | 整数倍率ではドットの形がそのまま大きくなる。端数倍率では列ごとの幅が不均等になる。文字の細部は元画像の解像度まで | 史料画像の原形保持、比較用、意図的にドットを見せる小図柄 |
| 描画先で再描画 | 文字の輪郭が高密度で描かれ、曲線や斜め線の角が自然になる。整数に乗らない直線は画素の被覆率に応じて薄く見えることがある | アイコン、文字、再生グラフ、曲線 |
| 描画先で再描画し、直交する枠線をピクセルに整列 | 古典的な1論理単位の明暗の段が残る。端数倍率では各帯のデバイス幅が1 pxまたは2 pxに変わるが、隣接する辺の継ぎ目は揃う | ベベル、GDI風の直交枠、グリッド、リサイズ境界 |

初期案は**文字とアイコンを描画先の解像度で描き、枠とグリッドにピクセル整列を施す**。ベベルの一段は1論理単位を基準にする。Retinaで全ての線を物理1 pxにすると、段が半分の太さに見える。1物理pxのヘアラインは補助目盛など用途を決めて使う。角のある図柄は矩形やパスで描き、色数の少ないピクセル絵が必要な箇所は1×・2×・3×の各アセットを持たせる。アンチエイリアスは文字・曲線に残し、ピクセル整列は矩形の塗りに使う。[Appleのピクセル境界合わせ](https://developer.apple.com/library/archive/documentation/GraphicsAnimation/Conceptual/HighResolutionOSX/APIs/APIs.html)

### 整列の計算

軸に平行で一様スケールの描画面を想定する。配置がバッキング座標で `origin`、論理→バッキング倍率が `scale`、論理座標で辺が `edge` のとき、整数座標へ整列した辺は `round(origin + edge * scale)`。両端で変換し、幅は変換後の端点同士を引く。同じ辺を共有する部品は一度求めた端点を共有する。

```text
device(x) = round(origin + x * scale)
left      = device(x)
right     = device(x + width)
fill(left, right - left)
```

例として、原点が0、倍率1.5の二重枠を区切る0・1・2の辺は0・2・3。合計幅は3 backing pxで、各1論理単位の段幅は2・1 pxになる。二段の幅を個別に2 pxへ丸めると合計4 pxに膨らむ。リサイズやスクロールも共通の原点と端点を使い、音符の時刻やヒットテストの論理値と、表示用に整列した矩形を対応づける。枠線は両端を指定して矩形として塗り、ストロークの中央座標の扱いを避ける。

### JUCE 9で描く場合

1. 配色と書体、部品の基本寸法、各状態で使う枠の色順を設定データに置き、JUCEのLookAndFeelまたは小さな描画関数で再利用する。ボタン、入力欄、リストのイベント、Tab順、アクセシビリティは既存部品の機構に乗せる。既存の入口はリポジトリの [ProducerLook](../../apps/desktop/src/appearance/ProducerLook.h)。
2. コンポーネントの `paint` では、その描画先の `g.getInternalContext().getPhysicalPixelScaleFactor()` を解像度情報に使える。固定版JUCEのmacOS実装はCore Graphicsのユーザー空間からデバイス空間への変換からこの値を求める。厳密な整列にはスカラーに加えて描画先の原点・変換が要る。Cocoaとの境界で必要なら `convertRectToBacking:`／`backingAlignedRect:options:`、または1 device px単位のオフスクリーン画像上での矩形塗りを使う。コンポーネントの変換や分数原点がある場合は実際の描画変換を使う。[固定版JUCEのCore Graphics実装](../../third_party/JUCE/modules/juce_graphics/native/juce_CoreGraphicsContext_mac.mm) · [Appleのビュー座標とバッキング座標](https://developer.apple.com/library/archive/documentation/GraphicsAnimation/Conceptual/HighResolutionOSX/APIs/APIs.html)
3. アイコン／枠のラスタキャッシュは論理寸法、実際の描画倍率、色、状態、必要ならデバイス原点の小数部分をキーにする。倍率変更・外観変更で対応する描画を更新する。再生線など頻繁に動くものは動的に描き、静的な枠と別にする。表示先をまたぐ検証では、画面移動後に現在の倍率がキャッシュへ反映されたことまで確認する。
4. タイトル文字の字幅、ベースライン、タブの高さを実際のフォントで計測する。読める文字サイズとフォーカスを確保し、選択状態を色と輪郭・チェックの組み合わせで示す。高コントラスト設定では背景、文字、選択、フォーカスの配色を状態ごとに照合する。

## 4. 試作の使い方と追試

`index.html` をローカルファイルとしてブラウザーで開く。外部ライブラリの導入やサーバー起動は不要。見本は英語UIと合成ノートを使用し、再生ボタンは位置線と小節・拍を更新する。Inspectorでトラック名、チャンネル、Monitor、Mute、Loop範囲を編集でき、`Apply` が確定、`Revert` が保留中の編集を戻す。ページ再読込で初期サンプルに戻る。

| 確認対象 | 操作と期待値 |
| --- | --- |
| 世代差 | 95 → 98 → 2000を選ぶ。選択中のノートやタブを保ちながら、枠の配色、書体候補、タイトル、ツールボタンの通常状態が変わる。ViewのGradient captionsとInactive captionでタイトルを追試できる。 |
| UI倍率 | 100 → 125 → 150 → 200%。タイムラインの内側と見本全体の外側はそれぞれスクロールできる。比較セクションのDPRはこの操作で変化しない。 |
| 文字の輪郭 | 比較DPRを2×、比較対象を1×ビットマップ拡大にして、Applyボタンの左上と文字を比較。2×再描画の文字では1×のドットを複製して拡大した状態と異なる形になる。 |
| 端数倍率 | 比較DPRを1.25×または1.5×、右の比較対象を整列なしで再描画にする。枠の左上を拡大し、整列時の画素列と被覆率で中間色が出た列を見る。1×・2×・3×では、この比較図の整数座標の枠は同じ画素列になる。 |
| 操作状態 | Viewメニューの上下キー・Esc、トラックとノートの選択、タブの左右キー、Apply時の不正なLoop範囲、スクロールバー、再生・停止・表示倍率変更を試す。SpaceとF4は見本内のフォーカスで使う。 |
| 実際のDPR | 比較DPRを端末に合わせ、ウィンドウを異なる密度の画面へ移すか、ブラウザーでページズームを変える。端末DPRとbacking px表示の更新を確認する。 |

比較図はCanvasのCSS表示寸法を保ち、バッキング幅と高さを `round(CSSサイズ × DPR)` に設定する。再描画時の座標変換は丸め後の縦横の実倍率を使う。比較用DPRが端末のDPRと異なる場合、ブラウザーの表示にも再サンプリングが入る。その場合は拡大図とバッキング寸法の数値を比較する。見本全体はCSSで描画し、ピクセル整列の検証は下部の比較図で行う。[AppleのCanvas設定](https://developer.apple.com/library/archive/documentation/AudioVideo/Conceptual/HTML-canvas-guide/SettingUptheCanvas/SettingUptheCanvas.html) · [CSSOM ViewのdevicePixelRatio](https://drafts.csswg.org/cssom-view/#dom-window-devicepixelratio)

### 確認結果

macOSのGoogle Chrome 157でローカルHTMLを起動し、3世代の外観、4段階のUI倍率、メニューとキー操作、トラック選択・保留・確定・取消し、Loop範囲、ノート選択、横スクロール、再生位置を確認した。幅320 px・390 pxではページ幅内に収まり、見本内で横スクロールできる。DPRのバッキング寸法を1×、1.25×、1.5×、2×、3×で照合し、1×では二つの比較図が画素一致、1.25×・1.5×では整列の有無で画素差が出た。エミュレーション中にDPRとビューポート幅を変更し、自動モードが追従することも確認した。

旧Windowsの実行と既定スキームの取得、複数の物理ディスプレイ間での移動、JUCE上でのピクセル比較は未検証。2×・3×の描画比較はブラウザーのDPRエミュレーションで実施した。
