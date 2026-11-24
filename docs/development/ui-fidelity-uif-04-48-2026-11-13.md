# UIF-04-48 FileOutputの収録開始失敗

| 来歴・画像ID | 目視した状態 |
| --- | --- |
| O・`out-84-fileoutput-wave-recording.jpg`（413×193 px） | DirectMusic Producerの警告。左に黄色い三角、右に開始失敗と使用中・読み取り専用の可能性を示す文、その下に176文字の絶対パス。右下にOK。 |
| O・`out-95-short2-start.jpg`（413×180 px） | 同じ警告とOK。97文字の絶対パスに短縮され、警告は1行分低い。 |

原版では外部APFarm1に切り替えたSfxCowを使い、2つのパスで出力が作られなかった。OKの後にWaveボタンを押して失敗表示を解除できた。両方のパスに日本語が含まれ、WindowsのFileOutput内部で失敗した原因は記録から特定できない。[原版の長いパス](../../legacy/windows/docs/analysis/original-gui/figures/out-84-fileoutput-wave-recording.jpg) · [原版の短いパス](../../legacy/windows/docs/analysis/original-gui/figures/out-95-short2-start.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export-live.md#wave-の出力経路と警告)

L。macOS 15.6.1、Retina 2×、Release、1280×828 ptと900×828 pt。UIF-04-47で保存したShort WaveとFileOutput Studyを作業コピーで開いた。Automaticが外部AudioPathのFileOutputを選ぶ状態で、先に保存パネルでWAVの名前を確定し、開始ボタンを押す前に検証用の親フォルダーだけを権限0555にした。変更前はJUCEの警告に `Create temporary output: Permission denied` が出て、フルパスはなかった。OKの後も保存名が残り、ボタンは開始に戻った。[変更前の警告](../../local/evidence/ui-fidelity/UIF-04-48/before-warning.jpg) · [変更前のOK直後](../../local/evidence/ui-fidelity/UIF-04-48/before-after-ok.jpg)

警告を411 pt幅とし、左の黄色い三角、原版の警告文、折り返したフルパス、右下のOKを配置した。Macではフルパスの下に実際のエラーを1行加えた。151文字のパスで高さ181 pt、110文字では170 pt。原版の高さはパスの折り返しとタイトルバーの差を含む。長短とも途中で省略せず表示した。タイトルバーはmacOSのネイティブ表示。警告を閉じるとWaveの名前と赤いボタンが残り、もう一度Waveボタンを押すと名前が空になり、ボタンが灰色に戻った。狭幅の最終版ではEnterでOK、Spaceで解除でき、Transportは停止を保った。[長いパスの警告](../../local/evidence/ui-fidelity/UIF-04-48/main-warning-detail.jpg) · [短いパスの警告](../../local/evidence/ui-fidelity/UIF-04-48/narrow-warning-detail.jpg) · [OK直後](../../local/evidence/ui-fidelity/UIF-04-48/main-after-ok.jpg) · [解除後](../../local/evidence/ui-fidelity/UIF-04-48/narrow-cleared.jpg) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-04-48/ax.json)

FileOutputは開始時にすべてのWAVの一時出力を開いてからCore Audioへ接続する。途中で開けなければそれまでの一時出力も破棄し、開けなかった保存先を警告に表示する。両幅で失敗中に収録フレームはなく、失敗した試行のWAVや一時ファイルは残らなかった。長いパスでは同じフォルダーを0755に戻して再指定し、Short Waveを演奏してから手動停止した。48 kHz、ステレオ16-bit、283,648フレームのFileOutput WAV 1本が確定した。左右は同一で、先頭と末尾に無音があり、PCMの最大絶対値は6,950。PRO、SGP、AUP、WVPは入力と全バイト一致した。[再試行の確定表示](../../local/evidence/ui-fidelity/UIF-04-48/main-retry-saved.jpg) · [独立照合](../../local/evidence/ui-fidelity/UIF-04-48/verification.txt)

Release CTest 145件成功。既存の `wave_capture` に2本目を開けない場合の失敗パスと一時ファイルの検査を追加し、既存の収録・取消し・確定時の連番衝突も通過した。UIF-04-48は修正して受入。失敗原因を特定できたのはMac側の権限試験。原版で収録に成功した開始・自然終了・手動停止とPCMの比較はUIF-04-49で扱う。[Release CTest](../../local/evidence/ui-fidelity/UIF-04-48/ctest-release.log)
