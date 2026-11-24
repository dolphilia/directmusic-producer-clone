# UIF-05-42 Snap To Zero切替と波形の選択範囲

## 原版の観測

O。Zoom 1:64のSfxCowで `(527, 360) → (699, 360)` をドラッグすると、Snapオンでは22,008〜33,010、Length 11,003。オンからオフに切り替えてもその時点の選択は維持された。選択を外して同じドラッグを繰り返すと、22,016〜33,024、Length 11,009。どちらの選択も赤い背景に黒い波形を描き、Status Barの時刻は00.500〜00.750。Loopオフで選択中の右クリックでは、Set Loop From Selectionが有効、Find Best Loop End From Selectionが灰色だった。[Snapオン](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-06-snap-on-selection.jpg) · [切替直後](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-08-snap-toggle-off.jpg) · [Snapオフで再選択](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-09-snap-off-selection.jpg) · [選択中の右クリック](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-10-menu-snap-off.jpg)

D。配布物の `DLSDesigner.ocx` 5.3.0.900を実行せずに確認した。波形選択の処理は非負から負への交差を探し、クリックした位置をまたぐペアは初回探索に含めない。選択時刻のミリ秒欄はサンプルレートを1,000で整数除算してからサンプル番号を割る。44.1 kHzでは44サンプル単位の表示になる。配布版SfxCowのPCMを読み、22,008の直前と当点は103→−1,077、33,010は774→−99、スナップなしの22,016は−2,377→−1,342、33,024は−1,009→692と確認した。これらは原版の別起動追試に掲載された値と一致する。[該当命令の抜粋](../../local/evidence/ui-fidelity/UIF-05-42/reference/snap-excerpts.txt) · [別起動追試のPCM](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-tempo-restart.md#snap-to-zero-をオフにして再起動)

## macOS Release版の変更と照合

L。修正前は同じドラッグで22,018〜33,024を選んだ。この2点はいずれも負から正への交差だった。波形面のmono選択確定を静的資料の探索に合わせ、Status Barのミリ秒を揃えた。既存の全チャンネルを使うステレオの交差規則、ループ端のドラッグ、既存のPCM操作が使う探索は継続した。交差がない場合は元の位置を使う。8-bit monoの前後の交差、波形両端、交差なし、ステレオの保持を既存のWave編集テストで照合した。[修正前](../../local/evidence/ui-fidelity/UIF-05-42/before-on.jpg) · [選択の探索](../../modules/formats/src/wave_edit.cpp#L106)

L。UIF-05-41のループなし配布版WVPを使い、macOS 15.6.1のRetina 2倍、1280／900 ptで子窓を最大化した。原版の波形左端からの344→516論理単位を、Macの画面上の1,058→1,402 pxのドラッグに対応させた。Snapオン、切替直後、選択解除後にSnapオフで同じドラッグの順に、両幅で原版と同じ端点・長さ・時刻を確認した。切替直後の赤帯は画像上でも同じ位置。両幅で右クリックを採取し、オフのチェックなし、Set Loop From SelectionとFind Best Loop End From Selectionの有効・無効を確認した。Wave Toolsなどのメニュー構成と浮動Propertiesの外枠には前ケースで記録した差が残る。[1280 ptのSnapオン](../../local/evidence/ui-fidelity/UIF-05-42/main-on.jpg) · [1280 ptの切替直後](../../local/evidence/ui-fidelity/UIF-05-42/main-toggle.jpg) · [900 ptのSnapオフ](../../local/evidence/ui-fidelity/UIF-05-42/narrow-off.jpg) · [900 ptの右クリック](../../local/evidence/ui-fidelity/UIF-05-42/narrow-menu-off.jpg)

Snap切替前後の波形選択を修正して受入。試行後のWVP・PRO・両SGPは全バイト一致し、PCMとループ0件を独立に確認した。ReleaseビルドとCTest 145件が成功した。音声試験は実施していない。[操作とPCMの検証](../../local/evidence/ui-fidelity/UIF-05-42/verification.json) · [CTest](../../local/evidence/ui-fidelity/UIF-05-42/ctest-release.log)
