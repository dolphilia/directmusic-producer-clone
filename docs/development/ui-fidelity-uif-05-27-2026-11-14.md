# UIF-05-27 Overrideを入れ直した直後の表示と演奏を揃える

## 原版と変更前の観測

O。原版の画像2枚を目視した。Region PropertiesでOverride Wave Settingsをオンにすると、それまで灰色だったForwardが選択されたまま有効になる。Startは29,198、Lengthは23,176。未保存のSegment1再演奏では同じC#7の3ノートが表示され、調査本文は長い2音の1.690／2.215秒でループ後の1,134 Hzを検出したと報告している。[原版の操作と測定](../../legacy/windows/docs/analysis/original-gui/seg-14-dls-note-release.md#読み直した-region-の表示と録音) · [Overrideオン](../../legacy/windows/docs/analysis/original-gui/figures/dlsrelease-66-probe-reenable-override.jpg) · [再演奏](../../legacy/windows/docs/analysis/original-gui/figures/dlsrelease-probe-reenabled-playing.jpg)

L。前回の対照DLP（Region種別1／Wave種別0、Macの表示用フラグはオフ）を使った。変更前はオン直後にForwardが有効になり、保存前の演奏もForwardの参照WAVと全バイト一致した。チェック操作がRegionのループ種別を即時に更新していた。[変更前の画面](../../local/evidence/ui-fidelity/UIF-05-27/baseline-on.jpg) · [変更前の演奏WAV](../../local/evidence/ui-fidelity/UIF-05-27/outputs/baseline.wav)

## 修正と照合

L。Overrideが明示的にオフで、Regionの保存値とWaveの値が異なる場合は、チェックを入れた時点でWaveの値を編集欄に表示し、現在のRegionの `wsmp` で演奏を続ける。ラジオ、Loop、範囲などの値を明示操作するとRegionへ反映する。選択済みのForwardをクリックした場合も確定する。チェックだけを再び外すと元の表示に戻る。この状態は既存のMac独自チャンク `prlp` の値2に記録する。既存ファイルの値0／1を引き続き解釈し、通常の継承からOverrideをオンにした場合のWave値の取込みも既存試験と追加の回帰確認で照合した。ファイルを解析し直した状態、明示変更、取消しとUndoでの保存バイトと演奏用ループ種別を `dls_edit` で確認した。[保存値の処理](../../modules/formats/src/dls_edit.cpp#L278) · [Region Propertiesへの接続](../../apps/desktop/src/editors/ProducerProperties.cpp#L2269) · [試験](../../tests/dls_edit_tests.cpp#L36)

L。1280／900 ptの新しいReleaseプロセスで、オン直後にForward、81,438／29,198／23,176を表示した。双方でSample/Playbackを閉じ、保存前にSegment1を先頭から10.000秒まで収録した。48 kHz・16-bitステレオの10秒分の480,000フレームは両方ともLoop and Releaseの範囲書き出しと全バイト一致した。UIF-05-25と同じ測定倍率では、短い音は閾値未満で、長い2音の1,134 Hzは1.690／2.215秒。1280 ptで選択済みのForwardを明示クリックした後はForwardの書き出しと一致した。原版の元録音が手元にないため、原版の絶対音量は引き続き保留。実音の録音・聴取は未実施。[1280 ptの表示](../../local/evidence/ui-fidelity/UIF-05-27/main-reenabled.jpg) · [900 ptの表示](../../local/evidence/ui-fidelity/UIF-05-27/narrow-reenabled.jpg) · [900 ptの演奏中](../../local/evidence/ui-fidelity/UIF-05-27/narrow-playing.jpg) · [オン直後の収録](../../local/evidence/ui-fidelity/UIF-05-27/outputs/main-reenabled.wav) · [明示選択後の収録](../../local/evidence/ui-fidelity/UIF-05-27/outputs/main-forward.wav)

L。チェックだけをオン→オフにすると、灰色のForwardとLoop and Releaseの演奏へ戻った。明示選択の後は、Project Treeへフォーカスを移してEditのUndo DLS Region Playbackを選ぶと、チェック直後のLoop and Releaseへ戻った。Instrument Editorのテキスト欄にフォーカスが残った段階ではCommand-Zを押しても明示選択が取り消されず、その試行の演奏はForwardだった。各試行のDLP・SGP・PROは元のコピーと全バイト一致し、5プロセスすべてが終了コード0だった。Release CTest 145件、core ASan／UBSan 144件成功。原版の通常再読込でOverrideオフになる条件はUIF-05-26から引き続き保留。[チェック取消し](../../local/evidence/ui-fidelity/UIF-05-27/cancel-off.jpg) · [Undo後の収録](../../local/evidence/ui-fidelity/UIF-05-27/outputs/undo-menu.wav) · [検証結果](../../local/evidence/ui-fidelity/UIF-05-27/verification.json)
