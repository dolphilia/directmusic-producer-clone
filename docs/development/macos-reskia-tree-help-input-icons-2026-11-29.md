# TreeとHelpの日本語入力、メニューアイコンとカーソル

前回の展開候補でProject Treeを比較し、監査で見つかったメニューアイコンと専用カーソルの画像生成をReskiaへ移した。更新後の署名済みarm64 ZIPは `3d0166818683c9ddb09b168772e0cc28ada0040d12e47b953e8e466354f9b640`、展開した実行ファイルは `113261fbf2d637ff7205f0c54620a754c138622d5d25877f5d3eddd66122d046`。ベースは `d9ecc76d`。通常構成とReskia構成のarm64 ReleaseでCTestは各159件成功。候補、ハッシュ、画像、ログ、再現スクリプトは外部ディスクの `scratch/reskia-tree-ime.6l4NdL/` にある。[前回の候補](macos-reskia-script-ime-2026-11-29.md#展開候補の再試験)

## Project Treeの改名

`Windows Focus Baseline.pro` を日本語900 pt・Retina 2倍のAppKit窓で開き、`DenseStrips.sgp` の文書行をF2で改名した。同じ更新候補のJUCE描画とReskia／AppKitへの直接提示で、改名欄 `(126,215,92,16)`、変換中の「にほんご」 `(128,215,48,12)`、候補窓 `(112,231,244,280)` ptが一致した。入力欄内の文字の輪郭と、キャレット・選択の表示には画素差があった。

EscでIMEの候補と仮入力を取り消し、改名欄を閉じるEscの後にフォーカスがTreeへ戻った。取消し後に保存したSGPは入力と全バイト一致した。F2からやり直して「日本語」を変換し、1回目のReturnで文字を確定した。Command＋CとCommand＋Vで「日本語日本語」にし、改名のReturnで文書名を反映した。Treeへのフォーカス復帰と、文書名が従来どおりUndo／Redoの対象外であることを確認した。

保存したSGPは両方式で全バイト一致した。SHA-256は `57b2439758c581053b821598d6191959e0f0d5f26c1b5d010bd19c479dfeb823`。変更はRIFFの `UNAM` だけで、他のSGP 6本は入力と一致した。Projectは `filh` の保存時刻を除いて両方式で一致し、参照するSGPのサイズと表示名が更新された。別プロセスで同じProjectを開き、Treeの行と子文書タイトルに「日本語日本語」が復元された。記録は `final-{legacy,direct}/{edit,reopened}/` と `tree-final-results.txt`。

## アイコンとカーソル

子窓メニューの復元・最小化・最大化・閉じるアイコンと、Treeの幅調整、トラック選択、ノート、Waveループの専用カーソルは、画面に表示される前のSVG画像をJUCEでラスタ化していた。元のSVG、論理寸法、2倍のビットマップ、各カーソルのホットスポットを保ったまま、Reskiaを選んだときの画像生成をReskiaに接続した。メニュー画像は通常のAppKitバッキングに合成し、カーソル画像はmacOSのカーソルに渡す。[画像生成](../../apps/desktop/src/appearance/IconAssets.cpp) · [メニュー側の利用箇所](../../apps/desktop/src/appearance/ProducerLook.cpp#L1473)

`DenseStrips` の最大化中に子窓アイコンからメニューを開いた。両方式でメニュー本体は `(45,73,206,174)` ptで一致し、復元・最小化・閉じるのクリック領域も一致した。復元と最小化のアイコン領域は画素が一致し、閉じる行のアイコン領域の最大RGB成分差は14だった。Escで閉じて文書に戻った。Reskia試行で4種のアイコンの生成とクラシックメニューのAppKit提示を確認した。

Treeの区切りにポインターを置き、ScreenCaptureKitで候補のウィンドウだけを対象に、カーソルを含む画像と含まない画像を採取した。カーソルの差分の外接矩形は両方式で `(344,740,35,32)` px。区切りを38 ptドラッグしてガイドを表示し、Escで取消した後、ドラッグし直して幅172 ptから210 ptへの変更を確認した。Reskia側のログにTreeの幅調整、トラック選択、ノート移動・左右の伸縮の画像生成がある。画像、各段階の座標、レイアウト値は `geometry-{legacy,direct}/icons/` と `visual-results.txt`。

`Stereo.wvp` のループ開始・終了にポインターを置いて、両カーソルを同じ方法で撮影した。両方式とも開始の差分は `(395,680,29,41)` px・719画素、終了は `(521,680,29,41)` px・721画素だった。Reskiaで両画像を生成し、WVPは全バイト一致を保持した。カーソルの比較は `wave-checked-{legacy,direct}/wave/` と `wave-cursor-pixels.txt`。操作の比較によるループ値・PCMの検証は既存結果を引き継ぐ。[Waveのループ編集](macos-reskia-wave-dls-2026-11-29.md#wave文書)

## Helpの日本語入力

`Count Study.pro` の日本語HelpをF1で開き、索引と検索を両方式で比較した。索引欄と検索欄の矩形は `(325,272,226,25)` ptで一致した。索引で「セグメント」の取消しと確定を行い、候補の確定後に有効な結果が表示された。選択した文字をコピーして検索欄に貼り付け、検索中の「発音」の取消しと確定後にReturnで「切り替え、境界、発音の継続」を開いた。Command＋Wで元の「Six Eight」のセグメントに戻り、入力ファイルは全バイト一致を保持した。

初回は索引の候補選択が試行間で異なったため、候補一覧で矢印を使って同じ語を選び直した。「セグメント」の変換中の文字は `(330,277,70,14)`、候補一覧は `(314,296,274,280)` ptで一致。「発音」は `(330,277,28,14)` と `(314,296,244,280)` ptで一致した。確定・貼り付け後の検索結果と記事のAXは全バイト一致した。Reskia試行にHelpのAppKitバッキングとReskia出力が記録された。証拠は `matched-direct/help/`、`matched-verified-legacy/help/`、`help-matched-results.txt`。

## 範囲WAVの統合再試験

同じ展開候補で既存の統合音声9ケースを、AppKit窓のJUCE描画とReskia／AppKit描画の両方からオフライン書き出しした。対象はBandの2件とS1、S2、S3、S4の埋め込み・外部、S5、S6。18本すべてが以前の受入WAVと全バイト一致し、入力ファイルのハッシュを保持した。候補、フレーム数、入力とWAVのハッシュは `integrated-audio/comparison.json`。実機のCore Audioコールバックは下の復帰試験に記録した。[以前の統合音声](macos-reskia-integrated-2026-11-29.md)

## 描画面の一時的な失敗からの復帰

更新候補の `Param Proof.pro` を通常試行と `PRODUCER_RESKIA_TEST_FRAME_FAILURE_ONCE=1` の試行に分けて開いた。強制失敗ではJUCEへの切替が1回だけ出力され、その後同じ起動でReskiaのバッキング再作成、Reskia描画、Add Parameterの表示が順に記録された。両試行でVelocity Gainを追加し、Undo／Redo、保存、別起動を確認した。保存したSGPは全バイト一致し、SHA-256は `90674b1cdedf02d7c886448e555459634ad084a56af6bfc95be51e7409828f24`。

別起動後のPlay From Startでは、48 kHzでDLS 384,000フレーム、372,000非ゼロフレーム、レンダー期限超過と外部コールバック欠落が各0件だった。0〜6,144 tickのオフラインWAVも通常・復帰の間と前回で一致した。SHA-256は `c4201a7d5e96715a95cb408da027a586328c6b8858a14a9e774599ebe7cd93b4`。実機操作とログは `frame-recovery/` の `recovery-events.txt`、`{normal,recovered}/param-1/` と `{normal,recovered}/audio/` にある。[復帰試験の手順](macos-reskia-embedded-choice-2026-11-29.md#appkitバッキングの一時的な失敗)

## 再試験の入口

`icons.app.path` の実行ファイルは `icons.sha256` で照合する。残っているバンドルがなければ `icons.zip` を作業用の新しいディレクトリに展開して、パスを更新する。ビルド時のソースと入力は `icons-source.sha256` と `input-final.sha256` を参照する。入力・画面採取にはmacOSのアクセシビリティと画面収録を使った。

比較は `PRODUCER_TEST_APP_FILE` に `icons.app.path` を指定し、`tree.zsh`、`help.zsh`、`icons.zsh`、`wave-cursors.zsh` を各モードの新しい作業コピーで実行する。いずれも `legacy` と `direct` で共通部品、エディター描画とAppKitへの直接提示を切り替える。Treeは続けて別プロセス用の `reopened` を実行し、`verify-tree.py` でSGPとProjectを比較する。Helpは候補選択を揃えるため `matched` で始まる試行名を使う。今回の通常試行のAppKit出力ログは `normal-preview-audit.txt`。目視した画面と観測対象にした範囲の記録を残し、配布全体の判定へ引き継ぐ。
