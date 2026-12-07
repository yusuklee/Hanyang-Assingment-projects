import csv
import json
import os
import sys
from collections import defaultdict
from pathlib import Path
import pandas as pd
import requests

# tweet.json tweet객체 있는데 그객체 안에는 트윗정보(트윗한 시간대 도 포함), 트윗한 유저의 정보, news url
#context 같은거는 그냥 기존 main 실행하면댐 api없이도 그건 다운받는게 가능함
#여기서 뒤에 숫자 5개가 뉴스 id 인거 context 뽑는거는 main 그대로 써도 댈듯 아니면 입맛대로 좀바꾸든가


#API 사용하는 코드

go_fake = pd.read_csv("../dataset/gossipcop_fake.csv")
print(go_fake.head())
# go_fake 형태  gossipcop-2493749932  ...  284329075902926848\t284332744559968256\t284335...
BEARER_TOKEN = "토큰 입력"
#이거 BearerToken이 비밀번호같은거 이거 api넣을떄 입력해야지 데이터 받을수잇음 공개 ㄴㄴ



news_tweet = defaultdict(list)

for _, row in go_fake.iterrows():
    tweet_ids = str(row["tweet_ids"]).split("\t")
    news_tweet[row['id']] = tweet_ids




url = "https://api.x.com/2/tweets"     #이게 tweet 객체 부르는 api





tweet_temp = dict()
user_temp = dict()

#go twit 형태
# {
#     gossipcop-2493749932: [ 284329075902926848, 284329075902926847, ..]400개정도잇음 뉴스하나당 트윗수가 그정도댄다 ,   }
#     뉴스 id                 트윗 id

def get_response(tweets: list, news_id:str):
    ids = ",".join(tweets)

    res = requests.get(
        "https://api.x.com/2/tweets",

        headers={
            "Authorization": "Bearer " + BEARER_TOKEN
        },

        params={
            "ids": ids,
            "tweet.fields": "author_id,created_at,public_metrics",
            # public_metrics 는Like, retweet, reply, quote 의 개수들
            "expansions": "author_id",
            "user.fields": "username,name,description,public_metrics,created_at",
            # 유저의 public_metrics는 Follower/following counts

        }
    )
    data = res.json()

    # tweet 하나하나에 news_id 붙이기
    if "data" in data:
        for tweet in data["data"]:
            tweet["news_id"] = news_id

    return data


cnt=0 #지금 은 gossip-cop 2개만 해본거 다해보고싶으면 cnt없애면댐 근데 api 비용이 그만큼 들어서 2개만해봄
for news,tweets in news_tweet.items():     #for 문 한번돌면 gossipcop-2493749932: [ 284329075902926848, 284329075902926847, ..] 이거 하나 끝나는거
    if cnt==2:
        break
    cnt+=1
    # tweets = [ 284329075902926848, 284329075902926847, ..]
    


    for batch_start_index in range(0,len(tweets), 100):


        batch = tweets[batch_start_index:batch_start_index+100]
        data = get_response(batch,news)
        data['news_id'] = news
        

        for tweet in data.get("data",[]):
            tweet_temp[tweet["id"]] = tweet

        for user in data.get("includes", {}).get("users", []):
            user_temp[user["id"]] = user









DATASET_DIR = Path("../dataset")
with open(DATASET_DIR / "tweets.json", "w", encoding="utf-8") as f:
    json.dump(tweet_temp, f, ensure_ascii=False, indent=2)

with open(DATASET_DIR/"users.json","w",encoding="utf-8") as f:
    json.dump(user_temp,f,ensure_ascii=False,indent=2)


