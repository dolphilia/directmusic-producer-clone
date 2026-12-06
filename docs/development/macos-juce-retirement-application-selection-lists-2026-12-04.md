# 標準製品のListBox直接生成を撤去

GrooveのEmbellishment、Containerのオブジェクト一覧、Add/Remove Filesの3一覧を、製品の選択・行配置・AXに移した。Embellishmentでは無効なCustomの上下移動と履歴を、Containerでは複数選択と並び替え時の選択維持を引き継いだ。旧 `ProducerChoiceList` は比較構成で使う。[共用一覧](../../apps/desktop/src/appearance/NativeSelectionList.h) · [Groove](../../apps/desktop/src/editors/ProducerProperties.cpp) · [Container](../../apps/desktop/src/editors/ObjectGraphEditor.cpp)

arm64署名済み実行ファイルは `721ed6e89859b502e68fdb66bbac315f068f9e0a7c66128c5379d5d6250b2d7e`、ZIPは `e2cdd16accf33c161bb0a6b0576dce05fba9361b94590d6fa93eb2c3fd74d9ad`。標準160件、比較159件のCTestが通過した。標準の製品オブジェクトで `ListBox` を直接生成する翻訳単位は2から0になった。`TableListBox` の直接生成は7、`Viewport` は17翻訳単位に残る。標準リンクは `juce_graphics` 18入力と `juce_gui_basics` 5入力。描画専用60オブジェクトのJUCEヘッダー参照は0件だった。[候補と監査](../../local/juce-retirement-dec01/appkit-application-selection-lists-signed.Ozm14U/)

- `Runtime Set.cop` のAdd/Remove Filesを英語1280 pt・2×で開いた。初期、Type順、Reference Runtimeへの追加の3状態は、各1,457,280画素とAXが先行 `edf56d40…` に一致した。並び替え一覧のEsc、Embed／Reference間の追加と削除、Reset、保存・Undo／Redo・別起動を確認した。編集COPは先行と同じ `7bab0cfcd04e092961e8d7e42a923ec210dd0ba9bd5df95099c05d8441832aef`。本文の行はダブルクリックでContainer Reference Propertiesを開き、Escでファイルを維持した。旧手順でContent Identifierシートを独立AX窓として取得できず、本文の行と参照シートを主窓から調べる試行に変更した。
- `Embedded.sgp` のEmbellishmentでEndをクリックした後、下キーはCustomを飛ばしてNone、上キーはEndへ戻した。英語2×の3状態で各44,020画素とAX、両コマンドのSGPが先行と一致した。Groove Level／Rangeの数値、Esc、Undo／Redo、保存・別起動を日英で確認した。日本語1×では初回描画障害から復旧した。数値編集の保存SGPは日英で `16d44bc31ed2e598a197f4d4129f22ae4971e41a24bf872f727bae761f52b9e6` だった。

比較画像と保存値は署名済みの展開候補で採取した。署名候補265ファイルと試験資料448ファイルをCT2000X8へ保管し、ハッシュと展開後の署名を確認した。[試験資料](../../local/juce-retirement-dec01/appkit-application-selection-lists-proof.AW5Qbr/) · [保管台帳](../../local/external-storage/juce-retirement-application-selection-lists-2026-12-04.tsv)
