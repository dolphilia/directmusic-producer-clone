# SEG-14 Parameter Control の対象探索と Enable Play の再読込

2026-11-16。DirectMusic Producer 5.3.0.900 のコピーで **FarmGameProject > SfxAlarm** を調べた。**Flags > Enable Play** の再読込は原版の保存ファイルを使った。対象探索では埋め込み AudioPath から Echo1 を取り除いた複製と、試験 Tool を1件含む ToolGraph を使った。表示は Project Tree、Standard Toolbar、Status Bar、Transport Controls の4項目。採取画面の黒い矢印と青い光は操作ツールの表示。 [入力とハッシュ](../../../work/original-gui/SEG-14-parameter-targets/20261115T195905716Z/fixture.json) · [前回の曲線ごとの発音](seg-14-parameter-start-current.md)

## Enable Play のチェックを観測し、同じファイルで録音

Wave Part と Echo1 を PChannel 11 にそろえた [原版がオフで保存した SfxAlarm](../../../work/original-gui/SEG-14-parameter-targets/20261115T195905716Z/inputs/Flags-off/FarmGameProject/SfxAlarm.sgp) を使った。**Use Clocktime** はオン、Alternate Tempo は **x100%**。縦スクロールを下端まで動かし、WetDryMix のヘッダーをクリックして **F11 > Flags** を開いた。次の順でチェック欄、再生出力、ファイルの `trkx` を照合した。

| 操作 | Flags の Enable Play | 観測時のファイル → Ctrl+S 後 |
| --- | --- | --- |
| オフで保存したファイルを別プロセスで開く | オン | `0x40 → 0x50` |
| 同じエディターの Flags でチェックを外す | オフ | `0x50 → 0x40` |
| 同じ Project でエディターだけを閉じて開く | オフ | `0x40` を保持。再保存なし |
| 同じプロセスで Project を閉じて開き、エディターを開く | オン | `0x40 → 0x50` |

**Ctrl+F4** でエディターだけを閉じた回は、Project Tree に SfxAlarm が残った。論理ノードの **SfxAlarm** をダブルクリックすると編集画面が戻り、Flags はオフのまま。**File > Close Project FarmGameProject** で Project を閉じ、同じ `.pro` を開いた回は、保存ファイルがオフのままの時点で Flags がオンになった。別プロセスで開いた初回も同じ。各再読込後の Ctrl+S で曲線2本と指定パラメーターを保ち、Enable Play を含むトラックの値が `0x50` に変わった。 [Flags の保存値と再読込前後のハッシュ](../../../work/original-gui/SEG-14-parameter-targets/20261115T195905716Z/parameter-target-audit.json)

![オフで保存されたファイルを別プロセスで開いた直後。Enable Play はオン](figures/param-target-01-cold-on.jpg)

![同じエディターで Enable Play をオフ。Use Clocktime のチェックは残る](figures/param-target-02-live-off.jpg)

![エディターだけを閉じて開き直した後。Enable Play はオフ](figures/param-target-03-child-off.jpg)

![Project 全体を閉じて同じプロセスで開き直した後。Enable Play はオン](figures/param-target-04-project-on.jpg)

### 録音との対応

各条件で **Play From Start** を2回使い、既定出力を WASAPI ループバックで録音した。48 kHz、32-bit 浮動小数点、ステレオ。SfxAlarm.wvp の冒頭0.18秒で整列し、左チャンネルの原音と300 ms遅延成分を最小二乗で近似した。有効8テイクの相関は **0.983〜0.996**。 [時刻、整列、係数と差分の解析](../../../work/original-gui/SEG-14-parameter-targets/20261115T195905716Z/parameter-flags-audio-audit.json) · [解析コード](../../../work/original-gui/SEG-14-parameter-targets/20261115T195905716Z/measure_flags.py)

| 観測条件 | 1.27〜1.40秒の左の遅延成分係数 | 1.53〜1.95秒の残響 RMS |
| --- | ---: | ---: |
| オフ保存版を別プロセスで開く | 0.20037〜0.20070 | 0.02652〜0.02653 |
| Flags でオフへ切り替える | 0.13194〜0.13231 | 0.01476 |
| エディターだけを閉じて開く | 0.12988〜0.13161 | 0.01476 |
| 同じプロセスで Project を開き直す | 0.19943〜0.20014 | 0.02652〜0.02653 |

録音の変化はチェック欄の状態に対応した。Project 全体を開き直した回では、オンの発音とチェックを、まだディスク上に `0x40` が残っている時点で観測できた。 [別プロセスで開いた後の録音](../../../work/original-gui/SEG-14-parameter-targets/20261115T195905716Z/audio/Cold-off-file-01/output.wav) · [オフ切替後](../../../work/original-gui/SEG-14-parameter-targets/20261115T195905716Z/audio/Live-off-01/output.wav) · [エディターのみ再表示](../../../work/original-gui/SEG-14-parameter-targets/20261115T195905716Z/audio/Child-reopen-01/output.wav) · [Project 再読込後](../../../work/original-gui/SEG-14-parameter-targets/20261115T195905716Z/audio/Project-reopen-01/output.wav)

## DMOs の候補がなくなる条件

SfxAlarm に埋め込んだ AudioPath の Mix Group、Bus、Buffer を残し、Effect の一覧から Echo1 を取り除いた。空の Parameter Control トラックを右クリックすると **Add New Parameter...** は有効で、**Delete Parameter(s)** と **Draw Curve** は無効。タイムラインには **No Parameter Tracks** が表示された。 [AudioPath とトラックの比較](../../../work/original-gui/SEG-14-parameter-targets/20261115T195905716Z/parameter-target-audit.json)

![パラメーターを持たないトラック。No Parameter Tracks の表示](figures/param-target-05-empty-track.jpg)

![空のトラックの右クリックメニュー。Add New Parameter は有効](figures/param-target-06-add-menu.jpg)

**Add Parameter** の **DMOs** では Stage の選択肢が2つある。この AudioPath を持つ Segment では、`from the Segment's audiopath` の Object、PChannels、Parameter が空で、Object と Parameter のドロップダウンおよび OK は無効。Stage 自体は変更できた。 `from the Performance's active audiopath` に替えると **WavesReverb** と **InGain** が入り、OK が有効になる。OK 後はヘッダーが WavesReverb、時間領域が **InGain** に変わった。保存には WavesReverb のクラス、`prph` の index `0` と曲線0件が残った。

![Segment の AudioPath に DMO がない場合。対象欄が空で OK が無効](figures/param-target-07-no-segment-dmo.jpg)

![DMOs の Stage 候補。Segment と Performance の AudioPath](figures/param-target-08-dmo-stages.jpg)

![Performance へ切り替えると WavesReverb と InGain が選択される](figures/param-target-09-performance-dmo.jpg)

![WavesReverb の InGain を追加した時間領域](figures/param-target-10-performance-added.jpg)

### 既存の参照だけが残る場合

Echo1 の効果を除き、Parameter Control の参照と曲線を残した版も開いた。ストリップ名から **Echo1** が消え、**Feedback**、**WetDryMix** と時刻は残る。未選択の曲線はグレー。**Track Properties > Object** の Object と PChannels は空。曲線の塗りをクリックすると赤くなり、枠とハンドルが出た。Properties を開いたまま曲線を再クリックすると **-WetDryMix Properties** に切り替わり、端点 **25.000 → 59.000** と **Linear** を確認できた。再保存後も参照のクラス、パラメーター番号と曲線件数を保持した。 [対象を除いた入力と保存値](../../../work/original-gui/SEG-14-parameter-targets/20261115T195905716Z/parameter-target-audit.json)

![対象を失った WetDryMix。未選択の曲線がグレー](figures/param-target-11-missing-target.jpg)

![対象を失ったトラックの Object と PChannels が空欄](figures/param-target-12-missing-object.jpg)

![グレーの曲線を選択すると赤い塗りとハンドルが出る](figures/param-target-13-missing-selected.jpg)

![対象名のない -WetDryMix Properties に残る時刻、端点、形状](figures/param-target-14-missing-curve-properties.jpg)

## Tools の Stage とパラメーター選択

**Tools** に切り替えると Stage は **from toolgraph in this segment** と **from toolgraph in this segment's audiopath** の2つになる。グラフに読み込める Tool がない条件では、どちらも Object と Parameter が無効で空、OK も無効だった。試験 Tool の形式を埋め込んで通常の環境で開いた回では、Tree に Toolgraph が出たが、Designer の中央に Tool の列がなく、再保存した `DMTG` には `DMTL` が0件だった。 [通常の環境で開いて再保存したファイル](../../../work/original-gui/SEG-14-parameter-targets/20261115T195905716Z/saved/Tool-segment-sidecar-readback.sgp)

![Tools の Stage 候補。Segment のグラフと AudioPath のグラフ](figures/param-target-15-tool-stages.jpg)

![グラフがあっても Tool を読み込めない場合。対象と OK は無効](figures/param-target-16-unregistered-tool.jpg)

### 読み込める試験 Tool を1件配置

試験用に **Parameter Probe Tool** を作った。数値パラメーターは **Probe Level** と **Probe Mode** の2件。調査用の Producer コピーに COM のバインドを追加し、コピーの ToolGraph Designer だけが専用の一時ユーザーキーから Tool 名を取得するようにした。Parameter Control の `ParamStripMgr.dll` はインストール済みのものを使った。Tool の初回実装が保存データのチャンクヘッダーを欠いていたため、形式を修正してから両条件の追加と保存を取り直した。 [試験 Tool のソース](../../../work/original-gui/SEG-14-parameter-targets/20261115T195905716Z/probe_tool.cpp) · [COM マニフェスト](../../../work/original-gui/SEG-14-parameter-targets/20261115T195905716Z/tools/registration-free.manifest) · [Tool 一覧の参照先変更](../../../work/original-gui/SEG-14-parameter-targets/20261115T195905716Z/tools/probe-palette-redirect.json) · [読み込まれた部品](../../../work/original-gui/SEG-14-parameter-targets/20261115T195905716Z/tools/probe-loaded-modules.json) · [Tool のパラメーター取得ログ](../../../work/original-gui/SEG-14-parameter-targets/20261115T195905716Z/app/probe-calls.log)

![Designer の中央の Tool 列と Tool Palette の Parameter Probe Tool](figures/param-target-17-tool-designer.jpg)

| 試験 Tool を配置した位置 | Segment 側の Stage | AudioPath 側の Stage |
| --- | --- | --- |
| Segment の ToolGraph | **Parameter Probe Tool1**。Probe Level と Probe Mode。OK 有効 | Object と Parameter が空、OK 無効 |
| Segment の埋め込み AudioPath の ToolGraph | Object と Parameter が空、OK 無効 | **Parameter Probe Tool1**。Probe Level と Probe Mode。OK 有効 |

Segment 側の初回は **Probe Level** が選択されていた。Parameter のドロップダウンには2項目があり、**Probe Mode** を選んで OK を押すと時間領域に同名のパラメーターが出た。同じ Producer で AudioPath 側の素材を開くと、Tool がある Stage に切り替えた直後は直前に選んだ **Probe Mode** が出た。**Probe Level** を選び直すと、追加後の時間領域には Probe Level が表示された。Tool の PChannels 欄は両方で空欄。試験入力の Tool ヘッダーに書いた PChannel 配列は `[10, 12]` で、保存後は両条件とも `[999999]` になった。 [Segment 側の再試験保存](../../../work/original-gui/SEG-14-parameter-targets/20261115T195905716Z/saved/G2-segment-added-mode.sgp) · [AudioPath 側の再試験保存](../../../work/original-gui/SEG-14-parameter-targets/20261115T195905716Z/saved/G2-path-added-level.sgp)

![Segment の ToolGraph を選ぶと Tool のインスタンスと Probe Level が出る](figures/param-target-18-segment-tool.jpg)

![Parameter のドロップダウン。Probe Level と Probe Mode](figures/param-target-19-tool-parameters.jpg)

![Segment 側で Probe Mode を追加した結果](figures/param-target-20-segment-mode-added.jpg)

![同じ Segment で AudioPath 側の Stage に替えると対象が空になる](figures/param-target-21-no-path-tool.jpg)

![Tool を AudioPath に配置した素材。Stage を切り替えると直前の Probe Mode が出る](figures/param-target-22-path-tool.jpg)

![AudioPath 側で Probe Level に選び直した状態](figures/param-target-23-path-level-selected.jpg)

![AudioPath 側で Probe Level を追加した結果](figures/param-target-24-path-level-added.jpg)

保存した Parameter Control のクラスは両方で試験 Tool と一致した。Segment 側は Stage `0x1300`、Parameter `1`。AudioPath 側は Stage `0x2300`、Parameter `0`。保存された Tool の親もそれぞれ Segment と AudioPath で一致した。この試行は対象の列挙、選択、追加と保存を対象とし、Tool に曲線を送ったときの再生は未確認。 [2条件の保存構造とクラスの照合](../../../work/original-gui/SEG-14-parameter-targets/20261115T195905716Z/parameter-target-audit.json)

## 終了時の状態

試験用の一時ユーザーキーを削除し、インストール済み ToolGraph Designer の SHA-256 を開始時と照合した。元のコピーを **Project を閉じた状態で1件** 起動し、Alternate Tempo は **x50%**。 [一時キーの削除記録](../../../work/original-gui/SEG-14-parameter-targets/20261115T195905716Z/tools/probe-registration-cleanup-final.json) · [最終プロセス](../../../work/original-gui/SEG-14-parameter-targets/20261115T195905716Z/captures/99-original-processes.json) · [画像の対応とハッシュ](../../../work/original-gui/SEG-14-parameter-targets/20261115T195905716Z/published-parameter-target-figures.json)

![終了時の View。調査に使う4項目だけがオン](figures/param-target-25-final-view.jpg)

