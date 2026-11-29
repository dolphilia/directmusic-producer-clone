# macOS C++版のReskia描画移行計画

現行のWindowsクラシック外観と編集操作を基準に、C++版のアプリ内描画をReskiaへ段階的に移す。最初は現行のJUCEウィンドウ内で、横表示のSegmentにあるシーケンストラックをReskiaで描き、同じ文書を開いたままJUCE描画と比較する。後続の画面にも、比較を通過した配色・寸法・アイコン・操作状態の表現を使う。[現行C++版の実施計画](macos-windows-gui-followup-9ceedcdd-plan.md) · [現行のクラシック部品](../../apps/desktop/src/appearance/ProducerLook.cpp)

## 最初の試作

1. **比較の入口を用意する。** 現行Releaseを基準に、使用したソースの版と差分、設定、素材、ウィンドウサイズを記録する。Reskiaを組み込む試作構成で、同じアプリの「表示」メニューから「シーケンス描画」の「JUCE」と「Reskia」を選べるようにする。起動時の描画はJUCEとし、選択中の方式をメニューで確認できるようにする。切替時は開いている文書、フォーカス、選択、カーソル、Snap、ズーム、スクロールとUndo履歴を保つ。ドラッグ中に切替を要求した場合は、確定または取消しで操作が終わった時点で反映する。
2. **Sequence固有の描画を移す。** 折りたたみ・展開時のヘッダーと鍵盤、背景、拍とグリッド、ノート、選択色、ドラッグ中のプレビュー、半透明の挿入位置を順にReskiaへ移す。続いてCCの見出しとレーン、曲線、選択を揃える。時刻と音高の変換、行の高さ、クリップ範囲は既存Timelineから受け取り、描画とクリック判定で同じ値を使う。試作の入力配送、試聴、編集、履歴、スクロール、子コントロールは現行のJUCE経路を使う。[Timelineの描画と操作](../../apps/desktop/src/editors/Timeline.cpp) · [拍線と罫線](../../apps/desktop/src/appearance/PianoRollAppearance.h)
3. **描画結果を既存画面に合成する。** ReskiaのCPUラスタを表示中の行と更新領域に適用し、JUCEで画像として合成する。論理座標とデバイスピクセルの倍率、色空間、アルファとチャンネル順を揃え、リサイズ・倍率変更時に描画面を更新する。双方のモードで共通ルーラーと全トラックをまたぐ位置線を現行の処理に通し、位置線をReskiaで描いた行にも同じ順番で重ねる。Reskiaで描画面を作れない場合は、JUCE描画で編集を続けられるようにし、メニューとログで実際に使った方式を確認できるようにする。[現在位置と重ね描き](../../apps/desktop/src/editors/Timeline.cpp#L4030) · [C版のCPU描画の検証](../development/c-prototype-clean-release-2026-11-28.md#gles無効のcpu専用release)

最初のReskia依存は、既存C版で検証した固定コミット `b7e15639ead362c657bc63224b20539c536ae0b5` を使う。ルートCMakeから任意の試作構成として有効にし、既存のReskiaの取得・ビルド入力を共用する。作業コピー、外部ビルド、バンドルとログの配置は既存手順に従う。[固定依存と配布時の確認](../development/c-prototype-angle-2026-11-28.md#固定依存と展開候補) · [外部ディスクの開発手順](../development/external-storage.md)

## 最初の試作の受入条件

画像比較には同じビルド・文書・倍率でのJUCE／Reskia切替を使う。編集結果の比較には同一の開始ファイルから作った別々の作業コピーを使う。`EditPosition` を音符移動と保存の基準にし、複数トラック・CC・異なる拍子の例はWGUI-10／11で使った素材から選ぶ。現行版の鍵盤クリック修正を含めた基準を採取し、検証した版を記録する。[EditPositionの比較](../development/c-prototype-clean-release-2026-11-28.md#ウィンドウ文書日本語ime) · [TimelineとSequenceの既存受入](macos-windows-gui-followup-9ceedcdd-plan.md#3-作業順原版資料ケース別受入)

| 確認項目 | 合格条件 |
| --- | --- |
| 描画の切替 | 同じ窓でJUCE→Reskia→JUCEと往復できる。前面の文書、フォーカス、選択、再生位置、現在位置、ズーム、スクロール、Undo履歴は切替前後で一致する。Reskia描画が使われたことをログと画像で確認する。描画面の作成失敗を試し、実際の描画方式の表示とJUCEでの編集継続を確認する。 |
| クラシック外観 | 900／1280 ptのRetina表示で、行の境界、罫線の幅、拍と鍵盤の位置、音符の領域、SVG、文字のベースライン、選択色、折りたたみ時の配置を照合する。位置と寸法は同一のレイアウト値に一致し、文字のアンチエイリアスなどの画素差は範囲と理由を記録する。倍率を変更してから元に戻し、ぼけ、欠け、境界のずれが出ないことを確認する。 |
| 鍵盤と再生位置 | 時間が0以外の場所で白鍵と黒鍵を押し、矩形が音高の行へ移り、横位置とtickが保持される。試聴と押下表示を確認する。再生中と停止後に、背景色に応じた位置線の色、Sequenceと隣接トラックをまたぐ位置、スクロール端での描画を照合する。 |
| ノート・CCの操作 | 同じ座標でのノートの選択、挿入、移動、左右端の伸縮、Escでの取消しを試す。GridとNone、拡大とスクロール後、レーンの端で比較する。CCレーンの開閉、曲線の選択、ドラッグ、取消しも照合する。確定前のプレビュー、確定値、1操作分のUndo／Redoが両方式で一致する。 [ノートとSnap](../development/wgui-11-02-2026-11-20.md) · [ノートとCCの捕捉](../development/wgui-11-03-2026-11-20.md) |
| 保存と別起動 | 表示切替だけを行った作業コピーは開始ファイルと全バイト一致する。同じ編集を行った別々のSGPは、物理／論理tick、長さ、音高、Velocity、PChannel、対象CCの保存値を独立に照合し、別起動で同じ位置と値を表示する。バイト差があればRIFFの差分と理由を記録する。 |
| 再生中の応答とビルド | 同一機器・素材で再生中のスクロールとズームを両方式で繰り返し、描画時間のp95、画像合成の時間、音声コールバックの期限超過・欠落を記録する。操作を妨げる待ちやReskiaに起因して再現する音声欠落があれば、原因を解消して再測定する。通常構成とReskia試作構成をarm64 Releaseでビルドし、両構成で該当するCTestを通す。 |

構成・ビルド、実機GUI、保存・別起動、音声コールバックは実施記録に分けて記す。受入時は比較バンドルのハッシュ、入力、スナップショット、操作結果、計測値を開発記録にひも付ける。[開発・検証手順](../development/building.md)

## 後続の移行順

| 段階 | 作業と次へ進む条件 |
| --- | --- |
| 1. Sequenceで比較 | 現行JUCEウィンドウ内でReskia描画へ切り替え、上記の受入条件を通す。結果を他のエディターと共通部品の比較基準にする。 |
| 2. 共通部品の外観を揃える | ボタン、Propertiesのタブ、スクロールバー、コンボボックス、アプリ内メニュー、子窓の枠を順に移す。現行コードでJUCE標準描画に委ねている箇所は、既存のWindowsクラシック風部品の配色、寸法、状態表現を使う。通常・押下・無効・フォーカスを照合し、日本語入力欄ではキャレット、選択範囲、IME候補位置とキー配送を確認する。 [共通部品とJUCE標準描画の呼び出し](../../apps/desktop/src/appearance/ProducerLook.cpp) |
| 3. 独自描画を他の編集画面に広げる | Pattern、Wave／DLS、Band、ChordMapなどへ適用する。画面単位でクラシック外観、選択・ドラッグ、保存・再読込を照合する。CPU描画の計測で負荷の大きい箇所があれば、同じ画面と入力でReskiaのGPU経路を評価する。 [ReskiaのANGLE／Metal接続](https://github.com/dolphilia/reskia/blob/b7e15639ead362c657bc63224b20539c536ae0b5/docs/ja/guides/angle-ganesh.md) |
| 4. AppKitへウィンドウ管理を移す | 照合済みのReskia描画をAppKitのビューに接続する。メイン窓、浮動Properties、アプリ内の子文書を順に移し、2文書の前面切替・整列・最小化と復元、閉鎖時の保存／破棄／取消し、ショートカット、入力フォーカスを現行版と照合する。配布版の切替は既存の統合受入結果を確認して判断する。 [現行の子文書管理](../../apps/desktop/src/appearance/Workspace.h) · [2文書の受入記録](../development/reconstruction-gui-document-close-2026-11-12.md) |

## 進捗

2026-11-29。第1段階の比較基準を確定した。同一ウィンドウでの描画切替、描画面失敗後の編集と保存、鍵盤の時刻保持、900／1280 ptのRetina表示と実機の倍率2→1→2を確認した。ズームと横スクロール後もGrid／Noneでノート・CCの保存値が一致し、保存済みのCCを別起動で復元した。再生中の期限超過・欠落は各0件で、輪郭生成の修正後のReskia描画p95は5.35 ms。ドラッグ中のEscと切替の保留はCanvas診断で確認した。macOSの入力配送だけを通す追加の同時操作は未確認。第2段階はクラシックボタンの描画から始める。[試作・比較の記録](../development/macos-reskia-sequence-2026-11-29.md)

第2段階。クラシックダイアログとツールバーのボタン、共通のPropertiesタブ、スクロールバー、コンボボックス、アプリ内メニューと子窓の枠を試作に接続した。セグメントのPropertiesで日本語IMEの取消し・確定後の保存値が両方式で一致し、別起動で復元した。スクロールバーは矢印と両軸のつまみ、コンボボックスはSnapの確定・取消しとフォーカスを照合した。子窓の前面切替、上下整列、最小化と復元は2文書で照合した。押下中の外観と独立したOS候補ウィンドウの位置を追試し、各画面固有のタブは対象画面の比較時に確認する。[共通部品の記録](../development/macos-reskia-controls-2026-11-29.md)

第3段階の先行作業。第2段階で残る独立したIME候補一覧の位置は、アプリ単体の画面取得では確認できなかった。Patternのピアノロール、CCと折りたたみ時の要約をReskiaへ接続した。内蔵Patternは音符とピッチベンドの操作、Undo／Redo、保存SGPの全バイト一致、別起動、Core Audioと範囲WAVを比較した。StyleのPatternは保存STPの全バイト一致と別起動、Motifは要約と展開を確認した。[Patternの比較記録](../development/macos-reskia-pattern-2026-11-29.md)

Wave文書の波形・範囲・ループ、DLSの波形・Region鍵盤・音量エンベロープをReskiaへ接続した。両方式で操作、保存ファイル、別起動、試聴を比較した。Wave Trackはレーンと項目を移行し、Chimeのレイヤー・開始時刻の変更、Undo／Redo、別起動、Core Audioと範囲WAVを照合した。Treeからのドロッププレビューは追加確認に残る。[WaveとDLSの比較記録](../development/macos-reskia-wave-dls-2026-11-29.md)

Bandの表・ミキサー・鍵盤とChordMapのパレット・Signpost・グラフをReskiaへ接続した。ミキサーと鍵域、節点と接続先を通常GUIで編集し、両方式で保存ファイルの全バイト一致と別起動を確認した。[BandとChordMapの比較記録](../development/macos-reskia-band-chord-map-2026-11-29.md)

第4段階。AppKitが所有するメイン窓を試作し、同じビルドのJUCE窓と起動時の表示、拡大・復元、閉じる際の取消しとフォーカス、保存SGPを照合した。別起動したAppKit窓でSequenceのReskia描画も確認した。破棄と2文書の操作を含む回帰を確認し、浮動Propertiesの窓管理へ進む。[AppKitメイン窓の記録](../development/macos-appkit-main-window-2026-11-29.md)

共有の浮動PropertiesをAppKit窓へ接続した。同一候補でのタブ移動、実機の日本語IME、閉じた後のフォーカスと履歴、保存SGPと別起動を照合した。AppKit側はネイティブの拡大・復元を確認した。Wave項目・Wave Trackの専用PropertiesもAppKitへ接続し、Variation編集とUndo／Redo、保存・別起動・再生を比較した。次はアプリ内の子文書の窓管理。2文書の操作と閉じる際の破棄は統合の再試験に引き継ぐ。[AppKit Propertiesの記録](../development/macos-appkit-properties-2026-11-29.md)

アプリ内の子文書をAppKitのサブビューに載せる構成を試作した。2文書の上下整列、アクティブ表示とTransport対象、最小化・復元、閉じる際の保存／破棄／取消しを照合した。保存SGPと別起動の画像、8秒の範囲WAVは両方式で一致した。TreeからのWaveドロップの回帰を修正し、保存SGPを比較した。修正候補はZIPにまとめ、展開後の署名・起動とProject表示を確認した。次はウィンドウ操作の追加回帰、先行段階の未確認条件、統合候補の配布判定。[AppKit子文書の記録](../development/macos-appkit-documents-2026-11-29.md)

展開した配布候補で統合受入素材9件の範囲WAVを比較した。JUCE窓・AppKit窓・移行前の凍結ビルドの3方式すべてで全バイト一致した。AppKit側で境界リサイズ直後と全画面の子窓に見えた灰色の帯は、バッキングレイヤーの描画タイミングを揃えて修正した。再展開した候補で子窓の移動・境界リサイズ・左右整列・全画面切替、全画面での文書選択と実機再生を確認した。同じ候補で両方式の範囲WAVを再比較し、18本すべてが移行前の出力と一致した。共通ボタンの押下状態は、採取時刻を指定してマウスを保持したまま比較した。既定への切替は保留し、メイン窓の全画面解除・最小化からの復元と、先行段階に残るドラッグ中の入力と描画、IME候補位置を追試する。[配布候補の統合比較](../development/macos-reskia-integrated-2026-11-29.md) · [ボタン押下の実機比較](../development/macos-reskia-controls-2026-11-29.md#マウス押下中の表示)

macOSの［表示］に全画面の開始・解除を追加し、展開した候補で両方式の全画面・最小化からの復元、2文書の保持、Transport対象と窓の寸法を確認した。再構築後の展開候補でも、同じ音声素材9件・18本の範囲WAVが従来の比較と全バイト一致した。Propertiesの日本語変換中は、選択と入力の条件を揃えてOS入力クライアントが返す矩形の一致を確認した。候補一覧自体の位置は画面上で追試する。Waveドロップは両方式で同じ位置に配置され、Undo後の入力も一致した。診断では配置先への途中の移動通知が両方式とも0件だった。配置ガイドとSequenceのドラッグ中のEsc・描画切替を、押下を保持して途中の入力を送れる方法で追試する。配布版の既定切替は保留。[入力とウィンドウ状態の追試](../development/macos-reskia-integrated-2026-11-29.md#macosの入力とウィンドウ状態の追試)

同じ展開候補で、白鍵から黒鍵に移る際の時刻保持と押下中の画像を両方式で再確認した。黒鍵と挿入位置の比較領域650画素は完全一致した。残るノート・CC・Wave・IMEの4ケースは素材のコピーと証拠採取を一つの起動手順で再現できるようにし、それぞれ起動・画像採取・終了を確認した。配布版の再判定は、ドラッグ途中とIME候補一覧の実機確認後に行う。[押下中の鍵盤と残る実機試験](../development/macos-reskia-integrated-2026-11-29.md#押下中の鍵盤と残る実機試験の準備)

内蔵PatternのVariation Choicesと外部Styleの互換表をReskiaに接続した。両方式でセル編集、Undo／Redo、保存、別起動を照合し、別々の作業コピーへのSGP／STPの保存は全バイト一致した。格子と操作領域は保持され、文字・チェック印・無効行の点模様の画素差を記録した。[Variation Choicesの照合](../development/macos-reskia-pattern-2026-11-29.md#variation-choicesの格子と互換表)

macOSの通常入力経路で、SequenceのノートとCCのドラッグ中のEsc、描画切替の保留と操作終了後の反映を確認した。Waveのガイドは両方式で押下中の画面と移動通知を確認し、日本語IMEは入力欄とOS候補一覧を同時に撮影して位置を照合した。AppKit窓に重なったJUCEの影を除去し、修正後の展開候補で子窓の移動・境界リサイズ・整列、全画面の往復と最小化からの復元を確認した。[実機追試とAppKitの影の修正](../development/macos-reskia-integrated-2026-11-29.md#quartz入力による実機追試とappkitの影)

## 受入結果と配布判断

| 段階 | 結果と根拠 |
| --- | --- |
| 1. Sequence | 受入。描画の往復・失敗時の編集継続、クラシック外観と倍率往復、鍵盤の時刻保持、ノート・CCのプレビュー・取消し・履歴、保存・別起動、再生中の描画時間とコールバックを照合した。[Sequenceの記録](../development/macos-reskia-sequence-2026-11-29.md) |
| 2. 共通部品 | 受入。クラシック部品の状態・操作と、日本語入力の確定・取消し・復元を比較した。独立したOS候補一覧の位置と大きさも画面上で照合した。[共通部品の記録](../development/macos-reskia-controls-2026-11-29.md) |
| 3. 他の編集画面 | 受入。Pattern／MotifとVariation Choices、Wave／DLS、Band、ChordMapの対象画面を比較した。Waveのガイドは押下中の途中位置で照合した。[Pattern](../development/macos-reskia-pattern-2026-11-29.md) · [WaveとDLS](../development/macos-reskia-wave-dls-2026-11-29.md) · [BandとChordMap](../development/macos-reskia-band-chord-map-2026-11-29.md) |
| 4. AppKitのウィンドウ管理 | 受入。メイン窓・浮動Properties・子文書を比較し、2文書の操作、保存／破棄／取消し、窓の復元、フォーカスを照合した。最終候補で影の修正、全画面、最小化、Core Audioを追試した。[AppKitメイン窓](../development/macos-appkit-main-window-2026-11-29.md) · [浮動Properties](../development/macos-appkit-properties-2026-11-29.md) · [子文書](../development/macos-appkit-documents-2026-11-29.md) |
| 展開した配布候補 | 統合検証完了。通常構成とReskia構成でCTest各159件、範囲WAVは9件・計18本が移行前と全バイト一致した。実機のCore Audioは両方式で再生・停止し、期限超過と外部コールバック欠落は各0件だった。[統合検証](../development/macos-reskia-integrated-2026-11-29.md#最終の配布判定) |

2026-11-29。4段階の受入と統合検証を完了し、検証したarm64候補の対象範囲で **Reskia／AppKitへの既定切替可** と判定した。[配布判断](../decisions/0007-desktop-reskia-appkit-release-readiness.md)

アプリに残るJUCE描画の棚卸し、移行順と受入条件は[残るJUCE描画のReskia移行計画](macos-reskia-remaining-rendering-plan.md)を参照する。
