# users.json 의 유저들에 대해
#   - GET /2/users/{id}/followers  → 그 유저를 follow 하는 사람들 (팔로워)
#   - GET /2/users/{id}/following  → 그 유저가 follow 하는 사람들 (팔로잉)
# 각각 최대 5명만 받아서 저장
#
# 저장 위치:
#   dataset/follower/<user_id>.json   ← 그 유저의 팔로워 5명
#   dataset/following/<user_id>.json  ← 그 유저가 팔로잉하는 5명
#
# 참고: /followers, /following 둘 다 rate limit 빡빡 (15분당 15회)
# → 유저가 많으면 끊김. 이미 받은 파일은 skip 해서 재실행 가능하게 짜둠

import json
import os
from pathlib import Path
import requests

BEARER_TOKEN = "토큰 입력"
# import os
# BEARER_TOKEN = os.environ["X_BEARER_TOKEN"]   # 권장

DATASET_DIR   = Path("../dataset")
FOLLOWER_DIR  = DATASET_DIR / "follower"
FOLLOWING_DIR = DATASET_DIR / "following"
FOLLOWER_DIR.mkdir(parents=True, exist_ok=True)
FOLLOWING_DIR.mkdir(parents=True, exist_ok=True)

# users.json 읽기 — 구조: {user_id: {유저 객체}}
with open(DATASET_DIR / "users.json", "r", encoding="utf-8") as f:
    users = json.load(f)

print(f"유저 수: {len(users)}")


def get_users_endpoint(user_id: str, kind: str):
    """
    kind = 'followers' (그 유저의 팔로워) or 'following' (그 유저가 팔로잉)
    """
    url = f"https://api.x.com/2/users/{user_id}/{kind}"
    return requests.get(
        url,
        headers={"Authorization": "Bearer " + BEARER_TOKEN},
        params={
            "max_results": 5,    # 각 5명까지만
            "user.fields": "id,username,name,description,created_at,public_metrics,verified",
        },
    )


def fetch_and_save(user_id: str, kind: str, save_dir: Path):
    out_path = save_dir / f"{user_id}.json"
    if out_path.exists():
        print(f"  [skip {kind}] {user_id} (이미 있음)")
        return True

    res = get_users_endpoint(user_id, kind)
    print(f"  [{kind}] {user_id} status={res.status_code}")

    if res.status_code == 429:
        print("  → rate limit (429). 중단.")
        return False

    if res.status_code != 200:
        data = {"error_status": res.status_code, "body": res.text}
    else:
        data = res.json()

    data["user_id"] = user_id

    with open(out_path, "w", encoding="utf-8") as f:
        json.dump(data, f, ensure_ascii=False, indent=2)
    return True


for user_id in users.keys():
    print(f"[{user_id}]")
    if not fetch_and_save(user_id, "followers", FOLLOWER_DIR):
        break
    if not fetch_and_save(user_id, "following", FOLLOWING_DIR):
        break

print("완료")
