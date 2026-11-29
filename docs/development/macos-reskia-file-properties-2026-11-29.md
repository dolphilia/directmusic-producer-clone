# File Propertiesの読み取り専用パス

`FilePropertyDetails` のパス欄に共通のReskia文字描画を接続した。DesignとRuntime、Container参照のDesignで同じ部品を使う。読み取り専用の入力処理、選択、クリップボード、日時とサイズの表示は既存の部品が担当する。[パス欄](../../apps/desktop/src/editors/FilePropertyDetails.h#L17) · [共通の文字描画](../../apps/desktop/src/appearance/ProducerLook.cpp#L423) · [Container参照のDesign](../../apps/desktop/src/editors/ObjectGraphEditor.cpp#L59)

## DesignとRuntime

英語、1280 ptのメイン窓、Retina 2倍で `Meter Study.pro` を開いた。Project Treeの `Meter Sequence.sgp` のファイル行を選び、F11で410×410 ptの独立Propertiesを表示した。Designでパス欄をクリックし、Command＋A／Command＋Cで絶対パスをコピーした。選択した文字列とmacOSのクリップボードが入力ファイルの絶対パスと一致した。Deleteと文字入力を試してから再度コピーし、パスが変わらず、1.2 KB（1268 bytes）と更新日時も維持した。

Runtimeに切り替えると、ファイルが未生成でもProjectに登録された `../RuntimeFiles/Meter Sequence.sgt` をコピーできた。作成日時・更新日時・サイズはすべて `<Unknown>` となった。Designに戻って元のパスを再びコピーした。両方式でタブ、選択欄、日時、サイズのAX座標と表示値が一致した。ReskiaとJUCEでは文字の輪郭に画素差があり、パス欄の27,720画素中、Designの選択状態で3,693画素が異なった。見比べた画面では枠・選択範囲・文字の位置が揃っていた。計測は `file-properties/pixels.txt`。変更を保存する操作は発生せず、終了後のProjectと2つの文書は入力と全バイト一致した。[ファイル行の先行受入](wgui-08-03-2026-11-20.md)

## Container参照のDesign・Runtime・Cache

`Container ToolGraph Proof.pro` で `Showcase.cop` を開き、Container一覧のPropertiesボタンが参照の選択前は無効、選択後は有効になることを確認した。Treeで `Showcase` と `Reference Runtime` を展開した。ファイル行でF11を押し、続けてその配下の `Start — Alias Arrangement` をクリックして、浮動Propertiesを参照の表示に切り替えた。Designのパス欄を選択してコピーすると、`Alias Arrangement.sgp` の絶対パスと一致した。

Runtimeで `Reference Runtime`、Cacheで未選択のKeep cachedを確認し、再びDesignに戻った。両方式でタブ・パス欄・チェックボックスの表示値とAX座標が一致した。文書の参照一覧をクリックすると、両方式とも `AXOutline Container objects` へフォーカスが移った。Reskia側はAppKitバッキングへの `Text editor content` と `Container object rows` を通常操作のログに記録した。観測した暗黙のJUCE描画・合成は0件。5つの入力ファイルのハッシュを保持した。証拠は `container-file-properties.zsh` と `file-properties/container-{legacy,direct}/`。[Containerの先行受入](macos-reskia-container-toolgraph-2026-11-29.md#container)

## 展開候補と描画経路

ベースコミットは `d9ecc76d24957baf4ba44a608b47870a14746811`。直前の展開候補で旧描画とAppKitバッキングを比較し、更新候補でも同じ操作を再実行した。更新ZIPのSHA-256は `fc9e9d3c793b48ffeb12432144124e2edfd476c7c862570b5141d70751dc51d0`、展開した署名済みarm64実行ファイルは `8e9260d87edb8bb75d976e5e70ec6879d55638a22e02d5f9658b2a819227d39c`。通常構成とReskia構成のarm64 ReleaseでCTestが各159件成功した。[前回の展開候補](macos-reskia-output-channel-name-scroll-2026-11-29.md#描画先の記録と更新候補)

通常のReskia試行では、タブ、ページ枠、パス欄の `Text editor content` がAppKitバッキングへのReskia描画として記録され、この操作で観測した暗黙のJUCE描画・合成は0件だった。部品のReskiaを有効にしてAppKitバッキングを明示的に無効にした比較では、同じパス欄がReskia画像をJUCEで合成する経路を記録した。両経路でパスの選択・コピーとページ切替を確認した。

同じ展開候補で、Bandの2件とS1、S2、S3、S4の埋め込み・外部、S5、S6の範囲WAVを両方式で再出力した。18本が前回の基準と全バイト一致し、入力ファイルも一致した。証拠は `file-properties/integrated-audio/comparison.json`。[範囲WAVの比較基準](macos-reskia-integrated-2026-11-29.md#オフラインwavの統合比較)

同じ更新候補でAppKit描画面の作成を一度だけ失敗させた。実行ログでJUCEへの切替1件と同一プロセスでのReskia復帰を順に確認し、その後にOutput StatusのPChannel 5をF2で改名、Returnで確定し、開き直した欄に `Keyboard Probe` が出ることを照合した。証拠は `file-properties/recovery-events.txt` と `file-properties-recovery-direct/focus/`。[前回の強制失敗試験](macos-reskia-output-channel-name-scroll-2026-11-29.md#描画先の記録と更新候補)

入力ハッシュ、通常操作の画像とAX、実行ログ、構築とCTestの記録は、外部ディスクの `scratch/reskia-output-channels.osiEdD/` にある。操作は `file-properties.zsh`、証拠は `file-properties/{base,signed}-{legacy,direct}/` と `file-properties/signed-hybrid/`、パッケージハッシュは `file-properties.sha256`。試験は読み取り専用のため、両方式で同じパスの作業コピーを使用した。

次の検証用に、同じ更新候補で `Secondary Slots.pro` のツールバーからAdd Bookmarkを開いた。名前欄に初期値 `Host` と寸法280×22 ptが出て、Escで閉じた後も7つの入力ハッシュが一致した。本文、入力背景・枠、ボタンラベルはAppKitバッキングへのReskia描画として記録された。標準入力欄の文字・選択・キャレットを名指しするログはこの試行になかった。次はこの欄の出力経路を追い、確定・取消し・別起動を比較する。証拠は `file-properties/next-bookmark/`。[Bookmarkの先行受入](macos-reskia-bookmarks-2026-11-29.md)
