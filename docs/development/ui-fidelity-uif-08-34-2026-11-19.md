# UIF-08-34　Farm Demoで素材がない場合の起動と復帰

図32・33を目視し、Farm Demo実機資料は累計36/39点。配布Projectのコピーで、Script本体の欠落と、Scriptから再生するWaveの欠落を照合した。Waveの診断にファイル名を加え、両幅で編集と試聴へ復帰できることを確認した。[照合結果](../../local/evidence/ui-fidelity/UIF-08-34/verification.json)

## 原版のエラーと比較条件

O。図32・33はどちらも409×193 px。作業ディレクトリとその親に `res` がない状態で別の試験用Farm.exeを起動すると、`Unexpected error encountered` に `DMUS_E_LOADER_FAILEDOPEN (0x88781182)` と `CreateScriptFromFile`、行312が表示された。OKで閉じると同じコードの `OnInitDialog`、行144が開いた。本文によると、2枚目を閉じた後に通常のFarm Demoの窓は出ず、メインウィンドウを持たない試験プロセスが残ったため、調査者がパスとPIDを照合して終了した。本文と2枚は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` とバイト一致。試験時の起動・終了JSONは今回の環境にない。[図32](../../legacy/windows/docs/analysis/original-gui/figures/farm-32-missing-resources.jpg) · [図33](../../legacy/windows/docs/analysis/original-gui/figures/farm-33-missing-init-error.jpg) · [原版の素材なし起動](../../legacy/windows/docs/analysis/original-gui/ui-14-farm-demo-live.md#素材なしの起動) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-08-34/reference/windows-reference.sha256)

L・D。前ケースの配布Projectを幅ごとに3つ複製した。1つ目は `FarmMusic.spp`、2つ目は `SfxCow.wvp` だけを複製対象から外し、3つ目は全21ファイルを複製した。Project索引の内容は3つとも同じ。RIFFを読んで、FarmMusicの54行目が `SfxCow.Play(IsSecondary)`、SfxCow SegmentのWave参照が `SfxCow.wvp` であることを確認した。macOS 15.6.1のReleaseで本体は1280×828／900×828 pt、画像は2560×1656／1800×1656 px。警告は両幅とも800×432 px、Message Windowは1340×606 px。[比較コピーの準備](../../local/evidence/ui-fidelity/UIF-08-34/setup.py) · [RIFFと保存物の照合](../../local/evidence/ui-fidelity/UIF-08-34/verify.py)

## 欠落時の表示と復帰

L。Script本体がないProjectでは、Treeの `FarmMusic.spp (Unavailable)` をReturnで開くと、ファイル名と `No such file or directory` の警告が1枚出た。1280 ptではOKをクリックし、900 ptではReturnで閉じた。どちらも同じTreeの行へ戻り、下矢印で次のファイルへ移り、同じProjectのSfxCow Segmentを開けた。前後のCore Audio callbackは進行し、PrimaryとSecondaryは停止中で発音は0フレームだった。[1280 ptのTree](../../local/evidence/ui-fidelity/UIF-08-34/wide-script-missing-tree.jpg) · [900 ptの警告](../../local/evidence/ui-fidelity/UIF-08-34/narrow-script-missing-warning.jpg) · [900 ptの警告後の操作](../../local/evidence/ui-fidelity/UIF-08-34/narrow-script-missing-next-row.txt)

L・I。WaveだけがないProjectではFarmMusicを開ける。修正前に `dmSfxCow` を実行すると、Message Windowには54行目と欠落理由が出る一方、Waveの名前が判別できなかった。相対Wave参照の解決失敗時に保存されたファイル名を含め、両幅で `Line 54: Wave reference 'SfxCow.wvp': No such file or directory` を確認した。失敗したCowは予約も発音も0件。Message Windowを閉じると選択は `dmSfxCow` に戻り、同じProjectでCougarを試聴して70,427フレームで自然終了した。[修正前の診断](../../local/evidence/ui-fidelity/UIF-08-34/baseline/wide-wave-missing-message.txt) · [900 ptの修正後](../../local/evidence/ui-fidelity/UIF-08-34/narrow-wave-missing-message.jpg) · [1280 ptのCougar試聴](../../local/evidence/ui-fidelity/UIF-08-34/wide-cougar-playing.jpg) · [診断を生成する処理](../../apps/desktop/src/playback/WavePlayback.cpp#L175)

## 完全なProjectでの再試聴

L・D。両幅で同じプロセスのFileメニューから完全なProjectへ切り替え、Treeに `SfxCow.wvp` があることを確認した。再度 `dmSfxCow` を1回呼ぶと、Secondaryで69,517フレームのWaveを再生して自然終了した。48 kHz／16-bitステレオWAVの最初から最後の非ゼロ標本を含む62,677フレームは、両幅間および先行ケースの単独Cowとバイト一致した。収録には前後1秒以上の左右無音があった。通常終了後、両幅のPIDが消え、20＋20＋21入力ファイルのSHA-256と更新時刻が一致した。Debug／Release CTestは各147件成功し、`wave_resolver` で欠落診断、復旧後の相対参照、異なるGUIDの拒否を確認した。[1280 ptのWAV](../../local/evidence/ui-fidelity/UIF-08-34/wide-recovered-cow.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-08-34/narrow-recovered-cow.wav) · [単独Cowの先行照合](ui-fidelity-uif-08-22-2026-11-19.md) · [回帰試験](../../tests/wave_playback_tests.cpp#L832) · [Debug CTest](../../local/evidence/ui-fidelity/UIF-08-34/ctest-debug.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-08-34/ctest-release.log)

Script本体の警告と編集への復帰を根拠付きの近似として受入。参照Waveの診断は修正して受入。原版の独立窓の2段階表示、エラーコード、無窓で残ったプロセスの原因、スピーカー出力の録音・聴取は保留。次は図27のBirdの右クリックを照合する。
