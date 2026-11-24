# UIF-04-47 Transport OptionsのAudioPath切替

| 来歴・画像ID | 目視した状態 |
| --- | --- |
| O・`out-75-audiopath-choices.jpg`（150×80 px） | 上から APFarm1.aup: APFarm1、No Default Audiopath、Standard 3D (Dry)、Standard Mono、Standard Stereo、Standard Stereo & Reverb。最後の行が青い選択表示。 |
| O・`out-78-sfxcow-props.jpg`（391×200 px） | SfxCow Segment PropertiesのSegmentタブ。Start Timeの下の「Play on new instance of embedded audiopath」がオン。 |
| O・`out-80-trial-route.jpg`（1280×752 px） | Transport Optionsの左端でAPFarm1.aup: APFarm1を選択。PrimaryはSfxCow。TimelineにはPChannel 12のWaveがあり、自然終了後のElapsedは1.451秒。 |

実機記録では既定をAPFarm1に切り替え、SfxCowの埋め込み設定をオフにしてから再生した。APFarm1はPChannel 12にFileOutput1を持つ。別の実機記録ではNo Default Audiopathを選んだ後、Segment1と埋め込み設定がオンのSSBirdでPlay From Startを押しても停止状態を保った。[UI13の原版3枚](../../local/evidence/ui-fidelity/UIF-04-47/originals.jpg) · [実機の切替手順](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export-live.md#wave-の出力経路と警告) · [既定経路なしでの開始操作](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-options-live.md#既定-audiopath-と再生の組み合わせ)

L。macOS 15.6.1、Retina 2×、Release。1280×828 ptと900×828 ptの作業コピーを使用した。UIF-04-46のFileOutput Study.aup、PChannel 12で発音するShort Wave.sgp、その参照先Short Tone.wvpを使った。外部AudioPathにFileOutput1が1件あり、SegmentにはFileOutputを持たないステレオのAudioPathが埋め込まれている。変更前はTransport Optionsのボタンから別ダイアログを開く形式で、Segmentのチェックは操作できなかった。[変更前の選択画面](../../local/evidence/ui-fidelity/UIF-04-47/before-selector.jpg) · [変更前のSegmentタブ](../../local/evidence/ui-fidelity/UIF-04-47/before-properties.jpg)

Transport Optionsの左端に154 ptの選択欄を置き、外部候補を「ファイル名: 文書名」の形式で先に表示した。候補の順は原版の6行と同じで、初期値はStandard Stereo & Reverb。6行の一覧は高さ80 ptで、候補の文字幅に応じて横に広がる。最終版の900 pt幅でもFileOutput Study.aup: FileOutput Studyを一覧で読めた。閉じた選択欄は文字を収めるため長い名前の表示が縮む。SegmentタブはStart Timeの下でチェックできる。プロパティ窓の寸法、タイトルバー、タブの外観、Initial Tempo欄はMac側の既存表示を引き継いだ。[初期選択と候補順](../../local/evidence/ui-fidelity/UIF-04-47/main-choices.jpg) · [最終版の候補一覧](../../local/evidence/ui-fidelity/UIF-04-47/final-choices.jpg) · [埋め込みオン](../../local/evidence/ui-fidelity/UIF-04-47/main-embedded-on.jpg) · [埋め込みオフ](../../local/evidence/ui-fidelity/UIF-04-47/main-embedded-off.jpg) · [自然終了後の外部経路](../../local/evidence/ui-fidelity/UIF-04-47/main-external-ended.jpg)

通常幅で外部経路をクリックで選び、埋め込みチェックのオンとオフで各1回再生した。狭幅ではEscで選択を取り消し、F4・Home・Enterで外部経路を確定し、チェックのオフ、Undoでオン、Redoでオフを確認した。No Default Audiopathでは通常のPrimaryのPlay From Startが停止状態を保った。別プロセスで同じProjectを開くと、外部経路とチェックのオフが復元された。[狭幅での再生](../../local/evidence/ui-fidelity/UIF-04-47/narrow-external-playing.jpg) · [別起動のSegmentタブ](../../local/evidence/ui-fidelity/UIF-04-47/reopen-embedded-off.jpg) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-04-47/ax.json)

48 kHzのCore Audio callbackで、オン時は有効なFileOutputバッファーが0件、オフ時と別起動後は1件。全試行でWaveのフレーム数が増加し、ピークは0.095158、自然終了位置は1.449875秒だった。両幅の保存後、AUPとWVPはバイト一致。SGPは埋め込みDMAPを含む既存データを保持し、RIFFのサイズとMac版のオフ指定 `maof` の8バイトだけが変わった。PROの差分はSGPのサイズと更新日時に限られ、外部経路のGUIDはProjectごとのアプリ設定に保存した。[RIFFとcallbackの照合](../../local/evidence/ui-fidelity/UIF-04-47/verification.txt)

I。以前のMac版はDMAPがあるとネイティブの `DMUS_SEGF_USE_AUDIOPATH` が未設定でも埋め込みを再生していた。その文書の再生を保つため、明示的なオフにだけ `maof` を付け、オンでネイティブフラグをセットする。フラグがオフで `maof` のないWindows由来ファイルの意図は旧Mac文書と区別できない。Standard Monoはモノラル経路、Standard Stereo & ReverbはMacのステレオ経路に既存のEnvironmental Reverbを −18 dBのSendで加える近似。Standard 3D (Dry)はドライのモノラル経路で、空間化は保留した。[DirectX SDKの埋め込みAudioPath](https://documentation.help/DirectMusic/playingsoundsonaudiopaths.htm) · [DirectX SDKの標準AudioPath](https://documentation.help/DirectMusic/idirectmusicperformance8createstandardaudiopath.htm)

Release CTest 145件成功。UIF-04-47は修正して受入。標準経路の音色と残響の原版比較、実音の録音・聴取は未検証。FileOutputの収録開始失敗はUIF-04-48で照合する。[Release CTest](../../local/evidence/ui-fidelity/UIF-04-47/ctest-release.log)
