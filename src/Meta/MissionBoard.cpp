#include "Meta/MissionBoard.h"

namespace
{
MissionTraits traits(REALM_TYPE _realm, ENEMY_TYPE _boss, int _threat)
{
    MissionTraits result;
    result.realm = _realm;
    result.boss = _boss;
    result.threat = _threat;
    return result;
}
}

std::vector<MissionOffer> MissionBoard::getAvailableMissions()
{
    return {
        MissionOffer{
            Mission(2, 400, 3, "木もれ日の森", traits(REALM_FOREST, ENEMY_TYPE_NUMBER, 0)),
            "木もれ日の森", "★", RANK_SPARK, 100,
            "粉屋のおばあさん",
            "木の実を拾いに行った孫たちが 日暮れを過ぎても帰らないんだよ。どうか 灯を持って行っておくれ。",
            "「おかえり。スープが まだ温かいよ」――窓の灯が ひとつ もどった。"
        },
        MissionOffer{
            Mission(3, 520, 4, "胞子の谷", traits(REALM_FUNGAL, ENEMY_TYPE_NUMBER, 0)),
            "胞子の谷", "★", RANK_SPARK, 130,
            "薬師見習い",
            "光る胞子をとりに入った仲間が 谷でねむりこんでしまいました。吸いこまないよう 気をつけて。",
            "胞子の灯りに照らされて みんなで帰った。薬棚に 新しい瓶がならぶ。"
        },
        MissionOffer{
            Mission(3, 550, 5, "月影の遺跡", traits(REALM_RUINS, BOSS_ANTLER, 1)),
            "月影の遺跡", "★★", RANK_WICK, 170,
            "旅の測量士",
            "遺跡の奥で 地面が鳴ります。根の生えた 大きな角を見ました。測量隊が まだ中にいます。",
            "枯れ角の主は 静かに土へ帰った。角のあった場所に 若い芽が出ている。"
        },
        MissionOffer{
            Mission(4, 650, 6, "霧灯りの湿原", traits(REALM_MIST, BOSS_ANGLER, 2)),
            "霧灯りの湿原", "★★", RANK_WICK, 220,
            "渡し舟の船頭",
            "霧の中の灯を 追ってはいけねえ。あれは魚だ。うちの客が 何人も連れていかれた。",
            "霧が晴れて 川のむこう岸が見えた。船頭は 何年ぶりかに 歌をうたった。"
        },
        MissionOffer{
            Mission(4, 820, 7, "砂に眠る都", traits(REALM_DESERT, BOSS_GOLEM, 2)),
            "砂に眠る都", "★★★", RANK_CANDLE, 260,
            "隊商のかしら",
            "砂の下から 都が出てきた。荷を追って入った若いのが 石の番人に閉じこめられている。",
            "番人の面の下は からっぽだった。都の門が ゆっくりと 開いていく。"
        },
        MissionOffer{
            Mission(5, 900, 8, "炎の炉心", traits(REALM_VOLCANO, BOSS_FURNACE, 3)),
            "炎の炉心", "★★★", RANK_CANDLE, 320,
            "鍛冶ギルド",
            "炉の火が 山ごと持っていかれた。鍛冶場が冷えて 村の冬が越せない。職人たちも戻らない。",
            "村の炉に 火がもどった。その夜は どの煙突からも 煙がのぼった。"
        },
        MissionOffer{
            Mission(5, 950, 9, "氷晶の回廊", traits(REALM_ICE, BOSS_MOTH, 4)),
            "氷晶の回廊", "★★★★", RANK_LANTERN, 380,
            "雪見やぐらの守り",
            "回廊の灯が 一夜で凍りました。氷の翅の音がします。見回りの者が だれも帰りません。",
            "凍った灯が とけて いっせいにともった。蛾たちは 春の方へ飛んでいった。"
        },
        MissionOffer{
            Mission(6, 1050, 10, "止まった大時計", traits(REALM_CLOCKWORK, BOSS_CLOCK, 6)),
            "止まった大時計", "★★★★", RANK_BONFIRE, 450,
            "時計塔の徒弟",
            "時計が 真夜中で止まってから 朝が来ません。親方も 歯車のむこうに 消えました。",
            "針が ひとつ進んだ。それだけのことで 町じゅうの人が 泣いて笑った。"
        },
        MissionOffer{
            Mission(6, 1200, 12, "星の聖域", traits(REALM_SANCTUM, ENEMY_TYPE_NUMBER, 13)),
            "星の聖域", "★★★★★", RANK_BONFIRE, 520,
            "名のない手紙",
            "星を祀る者たちが 階段のとちゅうで 祈ったまま動けずにいる。声をかけてやってほしい。",
            "聖域の星は 人の数だけあった。ひとつずつ 名前を呼んで 連れて帰った。"
        },
        MissionOffer{
            Mission(8, 1650, 15, "夜の底", traits(REALM_ABYSS, BOSS_YONAKA, 8)),
            "夜の底", "★★★★★★", RANK_LIGHTHOUSE, 700,
            "灯守の宿一同",
            "すべての夜は ここから わいている。むかし 灯が消えた いちばん はじめの場所。いっしょに 朝を迎えに行こう。",
            "ヨナカは さいごに 小さな灯になった。それを ランタンに入れて 帰ることにした。"
        },
        MissionOffer{
            Mission(3, 850, 6, "番人めぐり", MissionTraits{REALM_RUINS, ENEMY_TYPE_NUMBER, 4, true, false, 0}),
            "番人めぐり", "★★★★", RANK_LANTERN, 420,
            "古い灯守の記録",
            "主たちの影は 夜ごと よみがえる。腕に覚えのある者は 六つの間を めぐるがよい。",
            "六つの灯を すべて ともした。記録の さいごの頁に 名前を書きそえた。"
        },
        MissionOffer{
            Mission(0, 200, 99, "底なしの夜", MissionTraits{REALM_ABYSS, ENEMY_TYPE_NUMBER, 0, false, true, 110}),
            "底なしの夜", "？", RANK_CANDLE, 100,
            "差出人なし",
            "どこまで降りても 底がない。帰りたくなったら 帰り糸を たぐること。",
            "どこまで行けたか。それだけが 手帳に残った。"
        }
    };
}
