# 範囲WAV書き出しの進捗とTimelineの描画範囲

負荷試験で、ピアノロールがクリップの外にある音符にも選択判定と塗りを行っていた。既存の音符矩形が現在の描画範囲と交差する場合だけ描くようにした。移動プレビューの矩形を使い、範囲にかかる音符の描画順、境界でのクリップ、選択の色、入力判定を引き継ぐ。位置線が下地を採取する際も同じクリップを使う。[音符の描画](../../apps/desktop/src/editors/Timeline.cpp#L6759) · [位置線の下地](../../apps/desktop/src/editors/Timeline.cpp#L4140)

ベースコミットは `d9ecc76d24957baf4ba44a608b47870a14746811`。先行候補の差分を引き継ぎ、今回変更した `Timeline.cpp` のSHA-256は `0ff291acf35521117dadf184722f4c785c833a2d6c21ba6d6671ecf6f5cd2710`。更新候補のZIPは `33f629982c0cd8e5df8706e3a9df0d23bde77bb2ab22e160049cd77f61faf46f`、展開実行ファイルは `ced3246d28a72a24fe209c4e6b79b7c77324774351661de5c22b16b66533c697`。署名とarm64を確認し、通常構成とReskia構成のReleaseでCTest各159件成功。候補、入力ハッシュ、ビルドと署名、試験の操作・画面・ログは外部ディスクの `scratch/reskia-progress-backing.L3isST/` にある。[直前の候補と位置線の受入](macos-reskia-horizontal-backing-2026-11-29.md)

## 通常の書き出しと取消し

`BandProject.pro` を日本語900 pt・Retina 2倍で、同じAppKit窓の旧JUCE描画とReskiaを切り替えて開いた。各試行に独立した作業コピーを使った。Command＋Option＋Eから、0〜1,536,000 tick・48 kHzの書き出しを開始した。両方式で濃紺の塗りが伸び、Cancel Exportの位置・大きさと有効状態が一致した。押して取り消すと書き出し先にWAVも一時ファイルも残らず、同じProjectに戻った。

そのまま0〜3,072 tickを別の出力先へ書き出した。両方式の48 kHz・16-bitステレオ96,000 framesのWAVは先行試験の出力と全バイト一致した。SHA-256は `aa7a37c23a725fdf051d5dbe097c722569b846b08c9ee4b40e687206ae985deb`。入力 `Band Host.sgp` は `24e9dc2d01b2b2865e3d808b708f45963fca3308f3eaddb312a87655fe37c52c`、`BandProject.pro` は `b761b6337575f75f3844743f14b20d5e6a7cae7491e7ce5bb71ad47dab0713b6`。入力5本のハッシュは各試行の前後で一致した。Reskiaの実行ログで `Classic progress bars — Reskia in AppKit backing` を確認した。通常比較は `progress-clipped-{legacy,direct}/`。[進捗の先行試験](macos-reskia-progress-bars-2026-11-29.md)

## 未確定の準備中と取消し中

同じProjectを複製し、Sequence Trackに50,000 tick以降の短い音符を60万件追加して準備の区間を長くした。入力生成とハッシュは外部ディスクの `dense-fixture.py` と各試行の `input.sha256`。負荷素材の `Band Host.sgp` はSHA-256 `0ab8772e8561d311a3e95d0511cd22749a6f29607a4c778f8a7118048c5f09c1`。通常の範囲書き出しからmacOSのSaveを押し、ScreenCaptureKitで対象窓を連続採取した。濃紺のブロックが複数並ぶ画面を観測してからCancel Exportを押した。アプリ内の時間や進捗値は変更していない。

両方式で `Preparing audio...` から `Cancelling...` に切り替わった。Retina画像で内側のブロック幅20物理pxと間隔40物理pxが一致した。取消し後の表示区間に両方式とも20種類のブロック位置を観測した。取消し完了後は進捗欄が消え、入力のハッシュを保持し、出力や一時ファイルを残さなかった。このReskia試行で観測した暗黙のJUCE描画・合成は0件。画面とログは `stripe-clipped-{legacy,direct}-press/`、画素と時系列は `stripe-analysis.json`、ラベルの確認補助は `stripe-{legacy,direct}-ocr.txt`。

18万音の予備試行では、ファイル選択に送ったCommand＋AがTimelineに届いたケースがあり、旧候補の描画ログに最大5,619 msを記録した。更新候補で同じ入力素材・操作列におけるCanvas描画は最大30.93 msだった。これは負荷素材に対する描画区間の観測値で、ファイル選択や準備を含む応答時間とは別の値である。未確定表示の比較ではファイル選択のSaveを直接押し、入力の取り違えを避けた。予備試行のログとスタックは `moderate-*` と `moderate-sample.txt` にある。

## 音符・位置線の回帰

更新候補の両方式で `EditPosition.sgp` を開き、7,520 tickを選んで白鍵と黒鍵をクリックした。試聴回数は0→1→2、位置線のX座標は551 ptを維持した。選択、白鍵、黒鍵の各状態で、先行候補と更新候補のReskiaのピアノロール内324,480画素が完全一致した。S4の `Embedded` ではPattern子ビューの再生位置線の移動と停止を、`Event Track Study.pro` では再生中のスクロール16回、ズーム12回と自然終了を両方式で再試験した。全入力が表示に反映され、48 kHzのCore Audioでコールバック欠落・期限超過・ルーティング欠落は各0件だった。証拠は `horizontal/` の `canvas-regression.json`、`position-pixels.json`、`pattern-pixels.json`、`timing.json` と各試行の入力ハッシュ・画面・ログ。

同じ候補での1試行ずつの比較で、入力から画面更新までのp95はReskiaでスクロール91.62 ms・ズーム100.80 ms、JUCEで60.25 ms・38.39 msだった。画面キャプチャの周期と入力のタイミングに依存する値として、旧描画との差を統合評価へ引き継ぐ。

同じ展開候補で先行の範囲WAV 9ケース全18本を再試験し、それぞれ先行候補と全バイト一致した。描画面を初回だけ強制失敗させる試行では、明示的なJUCE描画1回とReskiaバッキングへの復帰を確認し、その後にChordmap Propertiesの取消し・確定・Undo／Redoと保存、別起動での復元を照合した。証拠は `integrated-audio/comparison.json` と `recovery/events.txt`、`recovery/direct/{edit,reopened}/`。

書き出しと位置線の結果を展開候補の統合記録に加えた。アプリ全対象面の通常経路、異なる倍率の物理画面間の移動、およびズームの応答時間差の評価を引き継ぐ。既定切替は保留する。

## 次に引き継ぐチェックの混在表示

同じ展開候補の両方式でUIF-06-37の `FarmGameProject.pro` を複製した。Treeで `SSBird.sgp` を開き、PChannel 13のVar Switch PointをクリックしてCommand＋AとF11を実行した。EnterのChord ChangeとVariation 2の灰色のチェック、EnterとVariation 1の黒いチェック、Variation 3の空欄を比較した。両方式でチェック欄の矩形が一致し、抽出した各チェックの黒または灰色の画素数の差は1画素だった。ReskiaはAppKitバッキングへの描画を記録した。Projectの入力ハッシュは一致した。証拠は `marker-mixed-clipped-{legacy,direct}/` と `marker-pixels.json`。次は同じ選択からEnter側のChord ChangeとVariation 2を操作し、各マーカーの値、Undo／Redo、保存と別起動を照合する。[混在・一括編集の基準](ui-fidelity-uif-06-37-2026-11-15.md)
