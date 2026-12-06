# Sequence Controllerの親フォーム

## 描画と候補

Add New CC Trackの背景、2行の説明、RPN／NRPNの入力見出しと説明、上下スピン、OK／Cancelを専用Reskia面へ移した。説明の2行はSkParagraphで組む。スピンは共用の `PropertyFrame`、ボタンは `ClassicButtonPaint` を使用する。Controller欄・独立候補一覧と `ClassicTextInput` を引き続き使い、フォームの面はこれらの表示領域を避けて描く。AppKitのウィンドウを使い、選択と確定、履歴は既存の経路が仲介する。標準Releaseでは従来のフォーム背景と操作部品の描画を呼ばない。通常構成・比較構成のCTestは各160件・159件が通過した。[フォーム](../../apps/desktop/src/editors/SegmentCreation.cpp) · [標準CTest](../../local/juce-retirement-dec01/cc-parent-final-release-ctest.log) · [比較構成CTest](../../local/juce-retirement-dec01/cc-parent-final-compat-ctest.log)

先行候補の実行ファイルは `c92c15f9f6642614aa7816a1cb4fb684e952e7cdc17f33479c62d3f469ed8cc0`。標準Releaseのad hoc署名済みarm64 ZIPは `68a91057e527380161526543147376658d68b4bffcf4f0a009db01a0242e6afb`、新規展開した実行ファイルは `9733764ec109b74476e3f65eb3c988da5f019d0a76b1a694efc14ae86b6973bc`、同梱Reskiaは `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。新規展開後に署名を検証した。[候補と依存記録](../../local/juce-retirement-dec01/cc-parent-final-candidate/)

`Windows Focus Baseline.pro`（`5af8367449ffdbb4ce9c66e6d34201bb96b19c8886df48c14a734184f3d9092e`）の `EditPosition.sgp`（`5e89930a86d29878499001fc5aa84841f235cd88464d9134824db26079d07495`）を試験ごとに複製した。Treeから文書を開き、PChannel 1のCC欄の右クリックメニューからAdd New CC Trackを表示した。[素材と候補の来歴](macos-juce-retirement-sequence-controller-2026-11-30.md) · [親フォームの比較基準](../../local/juce-retirement-dec01/sequence-controller-parent-baseline-en2/)

## 編集と復元

英語2×でController一覧のPage DownとEndから末尾の127を表示し、Escで `PBend - create` へ戻った。RPNの0では `Pitch Bend Range` を表示した。日英の数値欄は `12ab345678` を12345に絞り、ReturnとEscで値とフォームを保持した。16384でOKは無効になり、16383で上スピンを押すと上限を保ち、下スピンで16382になった。TabでOKに移動し、Cancel後の素材一式が入力と一致した。PBendとRPN 130を確定し、保存・Undo／Redo・別起動を照合した。英語の先行と標準の保存SGPが全バイト一致し、SHA-256は `6da61984c60e0918693b395598b180abcc98b2a098aa0374a394c4addf6e9454`。[英語の先行候補](../../local/juce-retirement-dec01/cc-parent-old-en2/) · [英語の標準候補](../../local/juce-retirement-dec01/cc-parent-final-en2/)

日本語2×ではNRPN 999を確定し、履歴と別起動を照合した。先行と標準の保存SGPは全バイト一致し、SHA-256は `228aa517a4342d233d045064d801c0cd22504c2889bef2315f75eef6b2cd2c78`。独立したRIFF検査ではPChannel 1にPBendとRPN（保存値258）、別コピーのPChannel 1にNRPN（保存値1895）を確認した。[日本語の先行候補](../../local/juce-retirement-dec01/cc-parent-old-ja2/) · [日本語の標準候補](../../local/juce-retirement-dec01/cc-parent-final-ja2/) · [RIFF検査](../../local/juce-retirement-dec01/cc-parent-independent-saved.jsonl)

## 表示と復旧

英語2×で、親フォームの位置と382×146 ptの寸法を先行候補と照合した。初期画像は223,088画素のうち6,558画素が変わり、Controller欄の17,568画素とRPN入力欄の2,880画素はそれぞれ全画素一致した。説明の2行の文字幅は先行・標準とも313／212 pxで、2行目の上端が1 px異なった。説明全文、数値からの補足表示、無効時のOKとフォーカスを通常画像で確認した。[説明文字の計測](../../local/juce-retirement-dec01/cc-parent-text-ink.txt) · [英語2×の通常画像](../../local/juce-retirement-dec01/cc-parent-final-en2/)

日英1×／2×で初期・RPN／NRPN・無効・フォーカスの画像を比較した。英語2×のRPNを表示した診断PNGは764×236 px、SHA-256は `fa626a419f35fe68d3ec8a56e2248756317d9e90529b2485368ec0bb3c5df76a`。同じ状態の通常画像でタイトルバーを除いた比較では180,304画素のうち4,633画素が変わった。本文の2行、独立コンボ面、数値欄、ボタンを診断PNGで確認した。描画カーネルのコンパイル依存と未定義シンボルにJUCE参照は0件だった。[診断PNG](../../local/juce-retirement-dec01/cc-parent-final-diagnostic/) · [コンパイル依存](../../local/juce-retirement-dec01/cc-parent-final-candidate/paint-deps.log) · [未定義シンボル](../../local/juce-retirement-dec01/cc-parent-paint-undefined.txt)

親フォームの初回サーフェス失敗ではAppKitの状態表示を採取し、復旧後にRPNの保存と別起動まで確認した。2×→1×→2×で作成失敗を注入すると直前のReskiaフレームを保持した。2×復帰後のAXは元に戻り、窓内容の画素差は787／180,304、最大差は7だった。復旧後のNRPN 999は先行と同じ保存値で別起動できた。[画素の比較](../../local/juce-retirement-dec01/cc-parent-layout.txt) · [初回失敗と復旧](../../local/juce-retirement-dec01/cc-parent-final-initial/) · [倍率変更と復旧](../../local/juce-retirement-dec01/cc-parent-final-resize/)

## 音声の照合

入力、PBend＋RPN、NRPNからそれぞれ0〜6,144 tickを両候補で書き出した。48 kHzステレオの範囲WAVは6本とも非無音で192,000フレーム、SHA-256は `0b2f1ccb571ab53c779ee9dbc5fb98afb35d521bce854b3456aeed2b92b723ca` だった。PBend＋RPNの保存SGPを両候補で別起動し、MacBook Proのスピーカー出力の48 kHz Core Audio callbackで信号と再演奏、両Stopのピーク0を確認した。音響録音・聴取と物理ディスプレイ移動は全体の受入へ引き継ぐ。[保存値・範囲WAVとCore Audio](../../local/juce-retirement-dec01/cc-parent-audio/summary.json)
