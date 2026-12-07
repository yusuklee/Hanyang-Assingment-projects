# tweets.json 의 retweet_count > 0 인 트윗들에 대해
# X API v2 /2/tweets/{id}/retweeted_by 호출해서 리트윗한 유저 목록 받아옴
# 저장: dataset/retweet/<tweet_id>.json
#
# 참고: /retweeted_by 는 rate limit 이 매우 빡빡해서 (15분당 75회)
# 호출 자체를 retweet_count > 0 인 트윗만 골라 보냄

import json
import os
import time
from pathlib import Path
import requests

BEARER_TOKEN = "토큰 입력"
# import os
# BEARER_TOKEN = os.environ["X_BEARER_TOKEN"]   # 권장

DATASET_DIR = Path("../dataset")
RETWEET_DIR = DATASET_DIR / "retweet"
RETWEET_DIR.mkdir(parents=True, exist_ok=True)

# tweets.json 읽기
with open(DATASET_DIR / "tweets.json", "r", encoding="utf-8") as f:
    tweets = json.load(f)

# retweet_count > 0 인 트윗만 추리기
targets = [
    (tid, t) for tid, t in tweets.items()
    if t.get("public_metrics", {}).get("retweet_count", 0) > 0
]
print(f"전체 트윗: {len(tweets)} 개")
print(f"retweet_count > 0 인 트윗: {len(targets)} 개")


def get_retweeters(tweet_id: str):
    url = f"https://api.x.com/2/tweets/{tweet_id}/retweeted_by"
    return requests.get(
        url,
        headers={"Authorization": "Bearer " + BEARER_TOKEN},
        params={
            "max_results": 100,   # 한 번에 최대 100명까지 받아옴
            "user.fields": "id,username,name,description,created_at,public_metrics,verified",
        },
    )


for tid, t in targets:
    out_path = RETWEET_DIR / f"{tid}.json"

    # 이미 받아둔 트윗은 스킵 (재실행해도 안전하게)
    if out_path.exists():
        print(f"[skip] {tid} (이미 있음)")
        continue

    res = get_retweeters(tid)
    print(f"[{tid}] status={res.status_code} retweet_count={t['public_metrics']['retweet_count']}")

    if res.status_code == 429:
        # rate limit 걸리면 15분 기다리거나 중단
        print("  → rate limit (429) 걸림. 중단.")
        break

    if res.status_code != 200:
        data = {"error_status": res.status_code, "body": res.text}
    else:
        data = res.json()

    data["tweet_id"] = tid

    with open(out_path, "w", encoding="utf-8") as f:
        json.dump(data, f, ensure_ascii=False, indent=2)

print("완료")
