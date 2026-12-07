#API 쓰는 코드
# user-news interaction 만드는 스크립트
# tweets.json 은 gossipcop_fake 만 모은 거 → 라벨 전부 "fake"
#
# 결과 형태:
# {
#   "user_id_A": [["gossipcop-2493749932", "fake"], ["gossipcop-XXX", "fake"], ... 최대 10개 (최신순)],
#   "user_id_B": [...],
# }

import json
from collections import defaultdict
from pathlib import Path

DATASET_DIR = Path("../dataset")

# tweets.json 읽기 — 구조: {tweet_id: {author_id, news_id, created_at, ...}}
with open(DATASET_DIR / "tweets.json", "r", encoding="utf-8") as f:
    tweets = json.load(f)

print(f"트윗 수: {len(tweets)}")

# 유저별로 (created_at, news_id) 모으기
user_interactions = defaultdict(list)
for tweet in tweets.values():
    author_id = tweet.get("author_id")
    news_id   = tweet.get("news_id")
    created   = tweet.get("created_at")

    if not author_id or not news_id or not created:
        continue

    user_interactions[author_id].append((created, news_id))

# 유저마다 created_at 최신순 정렬 후 top 10
# 앞쪽: 실제 interaction (최신 먼저), 뒤쪽: padding
# mask: 1 = 실제, 0 = padding
SEQ_LEN = 10
PAD = ["<pad>", "none"]

result = {}
for user_id, items in user_interactions.items():
    items.sort(key=lambda x: x[0], reverse=True)   # 최신순
    top = items[:SEQ_LEN]
    real = [[news_id, "fake"] for _, news_id in top]

    pad_count = SEQ_LEN - len(real)
    history = real + [PAD] * pad_count          # 앞: 실제, 뒤: padding
    mask    = [1] * len(real) + [0] * pad_count # 앞: 1, 뒤: 0

    result[user_id] = {
        "history": history,
        "mask":    mask,
    }

print(f"유저 수: {len(result)}")

with open(DATASET_DIR / "user-news_interaction.json", "w", encoding="utf-8") as f:
    json.dump(result, f, ensure_ascii=False, indent=2)

print("저장 완료: dataset/user-news_interaction.json")
