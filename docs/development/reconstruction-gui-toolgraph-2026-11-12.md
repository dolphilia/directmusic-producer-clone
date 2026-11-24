# GUI-06C ToolGraph Designerの割当と処理順

2026-11-12（日本時間）。原版同梱Help（D）の左PChannel Group、中央のTool列と青い割当セル、右Tool PaletteをMac版に実装した。独立文書の作成一覧は原版の撮影（O）を参照した。PaletteにはMacで処理できる組込みVelocity Toolを載せた。原版HelpのDuration、Echoなどは図の例示で、調査時のWindows環境ではTool登録の存在を確認できていない。[原版調査と割当のHelp図](../../legacy/windows/docs/analysis/original-gui/ui-12-toolgraph-designer.md) · [既存のVelocity Toolの実装](reconstruction-r6-container-toolgraph-2026-11-11.md)

| 操作 | macOS Releaseでの照合結果 |
| --- | --- |
| 独立ToolGraphをProject Treeから開く | 空の中央ペインを確認。16チャンネルの追加を取り消し、PChannel 1だけで作成した。Toolを割り当ててからグループを1–2へ広げ、割当が引き継がれた。割当を外した状態を保存して別起動し、グループとOffを復元した。浮動PropertiesのGraph／Infoを確認した |
| Segment内のScene Velocityを開く | 既存のToolをPChannel 1へ限定し、AllとPChannel 2のセルはOffになった。PChannel 1で自動化されるToolの割当解除を試すとParameter Controlを理由に拒否され、元のセルを保持した |
| Tool Propertiesと列見出し | 2番目のVelocity Toolを0.48から0.50へ変更し、並べ替え前のProjectを保存した。次に列見出しをドラッグして2番目を先頭へ移動した。別起動で名前と順序、PChannel 1への割当を読み戻した。未登録ToolはPropertiesに非対応を表示し、GUID、`tolh` の拡張、Toolデータ、未知チャンクを含む列全体が同じバイトで残った |
| AudioPathの子ToolGraphを作成 | TreeのNew ToolGraphから空のGraphを開き、Group 2へPaletteのVelocity Toolをドロップした。セルをOffにしてもAllはOffのままで、再度Onにして保存した。ペイン境界をドラッグした。別起動後にAudioPathの子から開き、PChannel 2の割当を確認した |

## 保存値と演奏

Containerの照合で保存したProjectを複製し、Scene ArrangementにPChannel 1と2の音符を配置した。左がPChannel 1、右がPChannel 2で、どちらも同じDLSの速度域16／17の境界を使う。最後のPChannel 1の音符にはVelocity Tool 1のGainを0.52にするParameter Controlを置いた。Fixtureの未知クラスは合成GUIDで作成した。[入力生成](../../local/evidence/gui06c-toolgraph/fixture.cpp)

| 保存段階 | PChannel 1の先頭 | PChannel 2 | PChannel 1の自動化区間 |
| --- | --- | --- | --- |
| 開始時（0.63→0.48） | Velocity 16、左ピーク151 | Velocity 25、右ピーク706 | Velocity 15、左ピーク141 |
| 割当と0.50の確定（0.63→0.50） | Velocity 17、左ピーク480 | Velocity 52、右ピーク1467 | Velocity 16、左ピーク151 |
| 列変更・別起動（0.50→0.63） | Velocity 16、左ピーク151 | Velocity 52、右ピーク1467 | Velocity 16、左ピーク151 |

3段階とも48 kHz・96,000 framesのWAVを別プロセスで書き出した。DLS PCMから発音区間と無音区間を独立に計算した結果、全ステレオフレームで最大int16誤差は0。移動したToolを指す `proh` の出現順は0から1へ変わり、他のフィールドは一致した。最終Projectの別起動ではCore Audio callbackでDLS 36,000 framesを生成し、2秒で自然終了した。Container、Script、参照先Segment、DLSは編集前後で全バイト一致した。[独立RIFF・PCM照合](../../local/evidence/gui06c-toolgraph/verify.py) · [数値とハッシュ](../../local/evidence/gui06c-toolgraph/verified.json) · [別起動の記録](../../local/evidence/gui06c-toolgraph/reopened.json)

PChannel指定と処理位置はSDKの `tolh` を使う。Macの設計情報（I）としてグループ行を `LIST mpcg`、Tool名と割当なしを `LIST mted` に保存する。既存文書の空PChannel配列はAllとして読む。保存グループのない文書は既存の割当を1チャンネルずつ表示し、表示だけでは文書を書き換えない。All行から個別グループを選ぶと、そのグループに割当を限定する。WindowsでのMac独自設計情報の読み戻しと、任意COM Toolの実行は検証範囲外。[SDKのToolヘッダー](https://documentation.help/DirectMusic/dmusiotoolheader.htm) · [SDKのTool挿入と全PChannel指定](https://documentation.help/DirectMusic/idirectmusicgraph8inserttool.htm)

Debug／ReleaseのCTestは各141件、core ASan／UBSanは140件成功。`container_toolgraph` はグループと割当なしの往復、未知データ、再生対象からの除外、Parameter Controlが指すToolの割当を保護する試験を含む。次は同じProjectのScript DesignerとMessage Windowへ進む。
