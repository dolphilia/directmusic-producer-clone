# 外部ディスクを使ったmacOS開発

ソース、Git、JUCE submoduleと、受入の記録・代表証拠・回帰用の入力と基準出力はローカルのチェックアウトで扱う。実際に編集・再生する作業コピーと採取途中の資料はRTL9210B-CG、完了した資料の長期保管はCT2000X8を使う。受入済みの大容量証拠は、CT2000X8に保管してローカルのケースディレクトリから参照できる。

| 場所 | 用途 |
| --- | --- |
| `/Volumes/RTL9210B-CG/directmusic-producer-clone/build/` | CMakeのビルド先。通常のReleaseは `macos-release/` を再利用し、クリーンビルドや異なる構成が必要な場合は別のサブディレクトリを使う。 |
| `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/` | 比較用Projectの作業コピー、再試験用アプリ、試験用の設定、Gitから展開した比較資料、WAV・SMF・画像の採取。採用した入出力と検証条件はケースの資料に残す。 |
| `/Volumes/CT2000X8/directmusic-producer-clone/archive/` | 完了済みの比較資料、過去のビルド、配布候補の保存。移動時の日付ごとに移動元の相対パスを保つ。 |

## RTL9210B-CGでビルドする

チェックアウトのルートで実行する。まず `df -h . /Volumes/RTL9210B-CG` でローカルと作業用ディスクの空き容量を確認する。作業領域の作成前には、その既存の親の実際のマウント先を `df -P` で確認する。既存のCMakeキャッシュは `CMAKE_HOME_DIRECTORY` を確認し、別のチェックアウトを指す場合は専用の空ディレクトリを選ぶ。以下のコマンドは、ビルド先があればその実体、なければその親が目的のマウント上にあり、書き込める場合に構成へ進む。[通常の開発手順](building.md)

```bash
volume=/Volumes/RTL9210B-CG
work="$volume/directmusic-producer-clone"
build_dir="$work/build/macos-release"
mount_check_dir="$work/build"
if test -e "$build_dir" || test -L "$build_dir"; then
    mount_check_dir="$build_dir"
fi

df -P "$mount_check_dir" | awk -v volume="$volume" 'NR == 2 && $NF == volume { found = 1 } END { exit !found }' &&
    test -d "$mount_check_dir" && test -w "$mount_check_dir" &&
    cmake --preset macos-release -B "$build_dir" &&
    cmake --build "$build_dir" --parallel 4 &&
    ctest --test-dir "$build_dir" --output-on-failure --no-tests=error
```

構成、ビルド、CTestには同じ `build_dir` を渡す。Releaseアプリはその配下の `apps/desktop/producer_desktop_artefacts/Release/DirectMusic Producer.app` に生成される。CMakeキャッシュは構成時の絶対パスを含むため、外部とローカルを切り替える際は移行先で改めて構成する。通常の増分ビルドで更新する前に、再試験に必要な旧候補はケースの作業領域へコピーしてハッシュを記録する。

WGUIのケース別の作業コピー、ローカル代替先、WGUI-17-01の専用ビルド先は現行計画に従う。[現行計画](../plans/macos-windows-gui-followup-9ceedcdd-plan.md#4-1ケースの進め方)

## CT2000X8の保管資料を参照する

2026-11-20に旧UIF資料と過去のビルド108件、合計約62.6 GiBを `archive/2026-11-20/` へ移動した。`local/evidence/ui-fidelity`、`build/wgui-06-01`、`build/wgui-07-01` などの採取時のパスからは、CT2000X8のマウント後にシンボリックリンクでたどれる。`local/evidence/wgui-5a6974aa` の前回の統合受入資料と `local/evidence/wgui-9ceedcdd` の今回の比較資料・索引はローカルに置いている。当時の候補を再試験する場合は、リンク先のアプリ一式をRTL9210B-CGの作業領域へ複製して、記録のハッシュと照合する。

保管するProjectは参照素材と同じ相対配置で、候補アプリはバンドル一式で扱う。CT2000X8のマウント先・空き容量・書込みを確認し、`archive/<日付>/` にコピーする。ローカルの資料はチェックアウトから、RTL9210B-CGの作業資料は同ディスクの `directmusic-producer-clone/` からの相対パスを保つ。バンドルの属性とシンボリックリンクを維持し、コピー後にSHA-256とリンクの参照先を照合する。保管先の既存資料と衝突する場合は別の保管先を使う。

RTL9210B-CGで採取した大容量証拠はCT2000X8へ直接コピーし、照合後にローカルのケースディレクトリからリンクできる。照合後に元のコピーを取り除く場合は、既存記録が参照する元パスにリンクを残す。元の絶対パス・保管先・照合結果を `local/external-storage/` の移動一覧に記録する。過去の実施記録には採取時のパスとハッシュを残す。ケースの図索引・ハッシュ・検証結果・再現手順はローカルのケースディレクトリに置く。保管先を外している間もそれらの記録を参照でき、収録や候補の実体が必要なときは保管先をマウントしてたどる。

保管したProjectで再試験する場合は、一式をRTL9210B-CGのケース別作業領域へコピーし、素材参照とハッシュを確認してから開く。保存済みの記録が実パスからリポジトリルートを求める場合や、過去のCMakeキャッシュを使う場合は、対象の保管ディレクトリを元の場所に戻して実行する。この場合は保管先からコピーして内容を確認し、元のパスにあるシンボリックリンクをそのコピーに置き換える。保管側の `manifests/` に通常ファイルのSHA-256とサイズ、シンボリックリンクの参照先を記録している。[移動一覧](../../local/external-storage/moves-2026-11-20.jsonl)
