# 浮動Propertiesの縦スクロールバーの描画退役

2026-12-02（日本時間）、段階2。共用 `PropertiesViewport` の縦スクロールバーを `NativeScrollbar` に接続した。レール、つまみ、矢印と押下状態を `ScrollbarPaint` がReskiaで描き、専用AppKitビューに提示する。ポインター操作、移動量、本文と入力欄のクリップ、フォーカスは既存のViewportと入力部品が仲介する。本文の寸法が変わったときは、更新後の全範囲と可視範囲をバーへ渡す。比較構成は従来の描画経路を使う。[Propertiesでの接続](../../apps/desktop/src/editors/ProducerProperties.cpp) · [バーの描画](../../apps/desktop/src/appearance/ScrollbarPaint.cpp)

## 候補と素材

先行候補はループ本文移行後の `55fc4332…`。描画や窓の切替用の環境変数を指定せず、各候補を独立した作業コピーで開いた。標準ReleaseのCTest 160件、比較構成159件が通過した。`ScrollbarPaint.cpp` のコンパイル依存にJUCEヘッダーは含まれない。[候補とハッシュ](../../local/juce-retirement-dec01/properties-scrollbar.EPIjhM/sha256) · [標準CTest](../../local/juce-retirement-dec01/properties-scrollbar.EPIjhM/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/properties-scrollbar.EPIjhM/compat-ctest.log) · [コンパイル依存](../../local/juce-retirement-dec01/properties-scrollbar-proof.tk6azL/paint-deps.txt)

| 対象 | SHA-256 |
| --- | --- |
| 展開済みarm64実行ファイル | `f43bb5672a0bee0247a69e35155ed5ae7dcac874ccb785ffebd6048d03456b80` |
| アドホック署名済みZIP | `b4908f5615b25240772202bf6f20ff471eaddd8831b86278530e662fd9e39568` |
| 入力 `Transport.pro` | `4414d71e7550c167691c94bc4f043910330fba1773bdfa7a3a95f1fe3d4cfbfd` |
| 入力 `Transport Proof.sgp` | `1d5a592eee79c8999d42cd0009564fbec2d71e7fb6ff7bd12abfc4876e8c8dc8` |

## ループのスクロールと保存

`Transport.pro` の `Transport Proof.sgp` でF11から「ループ」を開く。391×200 ptでClock Time Endに5桁の小数を入力し、本文にエラーを出して38 ptのスクロール範囲を作った。下矢印で16 pt、上矢印で0 pt、レールをクリックして末尾38 ptと先頭0 pt、つまみをドラッグして末尾38 pt、ホイールで先頭0 ptに移った。本文エラーのAX座標から計測した移動量は日英とも先行と一致した。上へ戻ってEscで入力を取り消すと、Endへのフォーカスと `5000.5` msを確認できた。Endに `5000.625` msを指定し、保存と別起動を照合した。日英のSGPは先行と全バイト一致し、SHA-256は `4abe2db51317f449373213b409230c54780213adada073523c460f006703796d`。[操作手順](../../local/juce-retirement-dec01/properties-scrollbar-proof.tk6azL/scrollbar.zsh) · [英語の画面、AXと保存値](../../local/juce-retirement-dec01/properties-scrollbar-proof.tk6azL/native-en/) · [日本語の画面、AXと保存値](../../local/juce-retirement-dec01/properties-scrollbar-proof.tk6azL/native-ja/)

日英の通常表示は同じ測定結果だった。1×の1,188画素中163、2×の4,752画素中2,201にRGB差があり、最大差はそれぞれ5と6だった。2×のホバー、矢印押下、ページ移動、ドラッグ、末尾と復帰も比較し、最大差は押下時の17だった。日英の `--snapshot-properties` の診断PNGでバーを確認した。[1×の通常表示](../../local/juce-retirement-dec01/properties-scrollbar-proof.tk6azL/rail-en-normal-1x.txt) · [2×の通常表示](../../local/juce-retirement-dec01/properties-scrollbar-proof.tk6azL/rail-en-error-top-2x.txt) · [2×の押下](../../local/juce-retirement-dec01/properties-scrollbar-proof.tk6azL/rail-en-press-up-2x.txt) · [2×のドラッグ](../../local/juce-retirement-dec01/properties-scrollbar-proof.tk6azL/rail-en-drag-thumb-2x.txt) · [英語の診断PNG](../../local/juce-retirement-dec01/properties-scrollbar-proof.tk6azL/native-en/edit/appkit-loop.png) · [日本語の診断PNG](../../local/juce-retirement-dec01/properties-scrollbar-proof.tk6azL/native-ja/edit/appkit-loop.png)

`PRODUCER_SCROLLBAR_SURFACE_FAILURE=initial` では、起動時の他のバーの記録に加え、「ループ」を開いてから初回失敗とAppKitの状態表示が記録された。`resize` では2×→1×→2×の倍率往復で旧フレームの保持を確認した。両方の復旧後、矢印、レール、ドラッグとホイールの移動量を通常試験と照合した。保存SGPは通常試験と全バイト一致した。[初回失敗と復旧](../../local/juce-retirement-dec01/properties-scrollbar-proof.tk6azL/fault-initial-en/fault-initial/) · [倍率変更時の失敗と復旧](../../local/juce-retirement-dec01/properties-scrollbar-proof.tk6azL/fault-resize-en/fault-resize/)

## 共用するPropertiesの回帰

`Container ToolGraph Proof.pro` の `Showcase.cop` でInfoを325×228 ptに縮めた。TabでSubjectから末尾のFileへ移る途中で本文がスクロールし、GUIDとInformationを経由する順序は先行と一致した。Fileのパスを全選択し、入力を試みた後もパスとCOPのバイトを保持した。[先行の狭いContainer](../../local/juce-retirement-dec01/properties-scrollbar-proof.tk6azL/container/baseline/) · [新候補の狭いContainer](../../local/juce-retirement-dec01/properties-scrollbar-proof.tk6azL/container/native/)

`Param Proof.pro` の `Velocity Arrangement.sgp` でVelocity曲線のParameter Curve Propertiesを開いた。ホイール操作でTypeのAX座標は先行・新候補とも88 pt上がり、Start Modeが操作できた。Escで欄へ戻り、Returnと下矢印でStart From Currentを確定した。保存SGPは先行と全バイト一致し、別起動で同じ開始モードを確認した。独立RIFF検査では `prcc` のフラグ0→1だけが変わり、Linear、両端の値、0〜1,536 tickを保持した。「ループ」で変わったのは `segh` のClock Time終端の `50,005,000`→`50,006,250`（100 ns単位）だった。[Parameter Curveの操作と保存](../../local/juce-retirement-dec01/properties-scrollbar-proof.tk6azL/parameter/native/) · [独立RIFF検査](../../local/juce-retirement-dec01/properties-scrollbar-proof.tk6azL/independent-riff.log)

## 音声と保管

保存したTransportのProjectを別起動し、48 kHzのCore Audio callbackで3回の折り返し、Elapsed 11.002125秒、Offset 5.000625秒での自然終了を両候補で確認した。再演奏中のStop Immediately後も無音を確認した。0〜3,072 tickの書き出しは96,000フレームのステレオWAVで、先行と全バイト一致した。SHA-256は `2d1b9b198474c7726123e64a9e474f9edeffc2e86459639cf46cd5811a12e413`。音響録音と聴取は統合試験へ引き継ぐ。[再生と停止の手順](../../local/juce-retirement-dec01/properties-scrollbar-proof.tk6azL/audio.zsh) · [WAVとCore Audioの照合](../../local/juce-retirement-dec01/properties-scrollbar-proof.tk6azL/final-audio.json)

署名済みの候補と再現素材、保存SGP、画像、音声をCT2000X8に保管した。コピー先の署名、保存値、全ファイルのSHA-256を照合した。[保管台帳](../../local/external-storage/juce-retirement-properties-scrollbar-2026-12-02.tsv)
