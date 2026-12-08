<h1 align="center">News Data EDA</h1>

<h4 align="center">가짜 뉴스 데이터셋 FakeNewsNet 의 뉴스 본문 · 트윗 · 리트윗을 모으는 스크립트</h4>

<p align="center">
<img alt="Python" src="https://img.shields.io/badge/Python-3-3776AB">
<img alt="X API" src="https://img.shields.io/badge/X%20API-v2-000000">
<img alt="Dataset" src="https://img.shields.io/badge/dataset-FakeNewsNet-555555">
</p>

[FakeNewsNet](https://github.com/KaiDMML/FakeNewsNet) 의 수집 코드는 옛 Twitter API v1.1 기준이라 지금은 뉴스 본문 수집만 동작한다. 여기에 X API v2 로 트윗 · 작성자 · 리트윗을 모으는 스크립트를 더했다.

| 파일 | 하는 일 | API 키 |
|---|---|:--:|
| `code/main.py` | 뉴스 본문 내려받기 (원본 코드) | 필요 없음 |
| `code/get_tweets_and_users.py` | 트윗 본문과 작성자 정보 | 필요 |
| `code/get_retweet.py` | 리트윗한 사용자 목록 | 필요 |

- 데이터셋 CSV 는 원본 저장소의 `dataset/` 에서 받는다.
- 토큰은 스크립트 위쪽의 `BEARER_TOKEN` 자리에 넣어 쓰고, 넣은 채로 커밋하지 않는다.

아래는 스크립트별 자세한 설명과 원본 README 다.

---

## 이 fork 에서 새로 추가된 것 (한국어)

원본 FakeNewsNet 코드는 옛 Twitter API v1.1 기준이라 지금은 **뉴스 본문 수집만** 동작합니다. 트윗/유저 데이터는 별도 스크립트에서 X API v2 로 받습니다.

### 파일 한 줄 요약

| 파일 | 역할 | API 필요? |
|---|---|---|
| `code/main.py` | 뉴스 본문(context) 만 다운로드 | ❌ |
| `code/get_tweets_and_users.py` | 트윗 본문 + 작성자(유저) 정보 | ✅ X API v2 |
| `code/get_retweet.py` | 리트윗 유저 목록 | ✅ X API v2 |

---

### 1. `code/main.py` — 뉴스 본문

원본 FakeNewsNet 의 main 그대로. `dataset/*.csv` 의 url 을 따라가서 기사 HTML 을 긁어옵니다. **X API 키 불필요.**

```bash
cd code
python main.py
```

- 출력: `code/fakenewsnet_dataset/<source>/<label>/<news_id>/news content.json`
- 예: `politifact/fake/politifact13038/news content.json` (폴더명 끝 숫자가 뉴스 id)
- 포함 필드: `title`, `text`, `images`, `publish_date`, `meta_data` 등

> 원본의 `tweets / retweets / user_profile / user_followers / user_following` 단계는 v1.1 API 가 막혀서 동작 안 함 → 그 부분은 `get_tweets_and_users.py` / `get_retweet.py` 로 대체.

---

### 2. `code/get_tweets_and_users.py` — 트윗 + 유저 (X API v2)

`dataset/gossipcop_fake.csv` 의 `tweet_ids` 컬럼을 읽어서 한 호출에 **트윗 + 작성자 유저** 정보를 같이 받아옵니다.

#### 동작 흐름

1. `gossipcop_fake.csv` → `{news_id: [tweet_id, ...]}` dict 변환.
2. 뉴스마다 트윗 ID 들을 **100개씩 배치** 로 묶어 `GET /2/tweets` 호출.
   - `tweet.fields=author_id,created_at,public_metrics`
   - `expansions=author_id` + `user.fields=username,name,description,public_metrics,created_at`
   - → 응답 한 번에 트윗 (`data`) + 작성자 유저 (`includes.users`) 가 같이 옴.
3. 각 트윗 객체에 `news_id` 를 붙이고, dict 에 **`id` 를 key 로** 저장 → 같은 트윗/유저 자동 dedup.
4. 두 파일로 분리 저장:
   - `dataset/tweets.json` — `{tweet_id: {트윗 객체}}`
   - `dataset/users.json` — `{user_id: {유저 객체}}` (중복 제거됨)

#### 왜 dict 로 저장하는가 (중복 제거)

같은 유저가 여러 뉴스에 대해 트윗했을 때 응답마다 `includes.users` 에 반복 등장합니다. dict 에 `id` 를 key 로 넣으면 같은 id 는 자동으로 덮어쓰기되어 **유니크한 유저만 남음**.

#### 데이터 양 조절 — `cnt`

```python
cnt = 0
for news, tweets in news_tweet.items():
    if cnt == 2:
        break
    cnt += 1
    ...
```

- 현재 `cnt == 2` → **뉴스 2건만** 시범 처리.
- 전체 다 받고 싶으면 if/break 라인 제거. (API quota 사용량 ↑)

#### 출력 예시

`dataset/tweets.json`:
```json
{
  "840305556736872448": {
    "id": "840305556736872448",
    "text": "Did Miley Cyrus and Liam Hemsworth ...",
    "author_id": "1729080414",
    "created_at": "2017-03-10T20:57:11.000Z",
    "public_metrics": {
      "retweet_count": 0, "like_count": 0, "reply_count": 0, "quote_count": 0
    },
    "news_id": "gossipcop-2493749932"
  }
}
```

`dataset/users.json`:
```json
{
  "1729080414": {
    "id": "1729080414",
    "username": "...",
    "name": "...",
    "description": "...",
    "created_at": "2013-09-...",
    "public_metrics": { "followers_count": 123, "following_count": 456 }
  }
}
```

---

### 3. `code/get_retweet.py` — 리트윗 유저 목록 (X API v2)

각 트윗의 리트위터를 받아옵니다. `/retweeted_by` 는 **호출 한도(rate limit)가 낮아서** `public_metrics.retweet_count > 0` 인 트윗만 호출하도록 필터링합니다.

---

### Bearer Token (중요)

`get_tweets_and_users.py` / `get_retweet.py` 상단의 `BEARER_TOKEN` 자리에 X Developer Portal 에서 발급받은 **App-only Bearer Token** 을 넣습니다.

**⚠️ 토큰은 GitHub 에 절대 그대로 push 하지 마세요.** 노출되면 X 가 자동으로 무효화합니다. 환경변수에서 읽도록 바꾸는 것을 권장:

```python
import os
BEARER_TOKEN = os.environ["X_BEARER_TOKEN"]
```

---

### 한계 (데이터 특성)

- FakeNewsNet 의 트윗 ID 는 대부분 **2012~2017년** 것 → 지금은 **삭제/비공개** 가 많음 (응답에 `errors` 옴).
- 살아있는 트윗도 `retweet_count == 0` 인 경우가 흔함 (작은 계정의 URL 공유 트윗이라 reach 없음).
- 결과적으로 retweet 데이터가 거의 비어있을 수 있는데, **코드/API 문제가 아니라 데이터 자체의 특성** 입니다.

---

## (이하 원본 FakeNewsNet README)

## FakeNewsNet

*** We will never ask for money to share the datasets. If someone claims that s/he has the all the raw data and wants a payment, please be careful. ***

***We released a tool [FakeNewsTracker], for collecting, analyzing, and visualizing of fake news and the related dissemination on social media. Check it out!***

***The latest dataset paper with detailed analysis on the dataset  can be found at [FakeNewsNet]***

**Please use the current up-to-date version of dataset**

Previous version of the dataset is available in branch named `old-version` of this repository.


## Overview  

Complete dataset cannot be distributed because of Twitter privacy policies and news publisher copy rights.  Social engagements and user information are not disclosed because of Twitter Policy. This code repository can be used to download news articles from published websites and relevant social media data from Twitter. 

The minimalistic version of latest dataset provided in this repo (located in `dataset` folder) include following files:

 - `politifact_fake.csv` -  Samples related to fake news collected from PolitiFact 
 - `politifact_real.csv` -  Samples related to real news collected  from PolitiFact 
 - `gossipcop_fake.csv` - Samples related to fake news collected from GossipCop
  - `gossipcop_real.csv` - Samples related to real news collected from GossipCop

Each of the above CSV files is comma separated file and have the following columns

 - `id` - Unique identifider for each news
 - `url` - Url of the article from web that published that news 
 - `title` - Title of the news article
 - `tweet_ids` - Tweet ids of tweets sharing the news. This field is list of tweet ids separated by tab.

## Installation    

###  Requirements:
 Data download scripts are writtern in python and requires `python 3.6 +` to run.
 
Twitter API keys are used for collecting data from Twitter.  Make use of the following link to get Twitter API keys    
https://developer.twitter.com/en/docs/basics/authentication/guides/access-tokens.html   

Script make use of keys from  _tweet_keys_file.json_ file located in `code/resources` folder. So the API keys needs to be updated in `tweet_keys_file.json` file.  Provide the keys as array of JSON object with attributes `app_key,app_secret,oauth_token,oauth_token_secret` as mentioned in sample file.

Install all the libraries in `requirements.txt` using the following command
    
    pip install -r requirements.txt


###  Configuration:

 FakeNewsNet contains 2 datasets collected using ground truths from _Politifact_ and _Gossipcop_.  
    
The `config.json` can be used to configure and collect only certain parts of the dataset. Following attributes can be configured    
  
 - **num_process** - (default: 4) This attribute indicates the number of parallel processes used to collect data.    
 - **tweet_keys_file** - Provide the number of keys available configured in tweet_keys_file.txt file       
 - **data_collection_choice** - It is an array of choices of various parts of the dataset. Configure accordingly to download only certain parts of the dataset.       
   Available values are  
     {"news_source": "politifact", "label": "fake"},{"news_source": "politifact", "label":    "real"}, {"news_source": "gossipcop", "label": "fake"},{"news_source": "gossipcop", "label": "real"}  
  
 - **data_features_to_collect** - FakeNewsNet has multiple dimensions of data (News + Social). This configuration allows one to download desired dimension of the dataset. This is an array field and can take following values.  
	              
	 - **news_articles** : This option downloads the news articles for the dataset.  
     - **tweets** : This option downloads tweets objects posted sharing the news in Twitter. This makes use of Twitter API to download tweets.  
     - **retweets**: This option allows to download the retweets of the tweets provided in the dataset.  
     - **user_profile**: This option allows to download the user profile information of the users involved in tweets. To download user profiles, tweet objects need to be downloaded first in order to identify users involved in tweets.  
     - **user_timeline_tweets**: This option allows to download upto 200 recent tweets from the user timeline. To download user's recent tweets, tweet objects needs to be downloaded first in order to identify users involved in tweets.
     - **user_followers**: This option allows to download the user followers ids of the users involved in tweets. To download user followers ids, tweet objects need to be downloaded first in order to identify users involved in tweets.  
     - **user_following**: This option allows to download the user following ids of the users involved in tweets. To download user's following ids, tweet objects needs to be downloaded first in order to identify users involved in tweets.


## Running Code

Inorder to collect data set fast, code makes user of process parallelism and to synchronize twitter key limitations across mutiple python processes, a lightweight flask application is used as keys management server.
Execute the following commands inside `code` folder,

    nohup python -m resource_server.app &> keys_server.out&

The above command will start the flask server in port 5000 by default.

**Configurations should be done before proceeding to the next step !!**

Execute the following command to start data collection,

    nohup python main.py &> data_collection.out&

Logs are wittern in the same folder in a file named as `data_collection_<timestamp>.log` and can be used for debugging purposes.

The dataset will be downloaded in the directory provided in the `config.json` and progress can be monitored in `data_collection.out` file. 

### Dataset Structure
The downloaded dataset will have the following  folder structure,
```bash
├── gossipcop
│   ├── fake
│   │   ├── gossipcop-1
│   │	│	├── news content.json
│   │	│	├── tweets
│   │	│	│	├── 886941526458347521.json
│   │	│	│	├── 887096424105627648.json
│   │	│	│	└── ....		
│   │	│  	└── retweets
│   │	│		├── 887096424105627648.json
│   │	│		├── 887096424105627648.json
│   │	│		└── ....
│   │	└── ....			
│   └── real
│      ├── gossipcop-1
│      │	├── news content.json
│      │	├── tweets
│      │	└── retweets
│		└── ....		
├── politifact
│   ├── fake
│   │   ├── politifact-1
│   │   │	├── news content.json
│   │   │	├── tweets
│   │   │	└── retweets
│   │	└── ....		
│   │
│   └── real
│      ├── poliifact-2
│      │	├── news content.json
│      │	├── tweets
│      │	└── retweets
│      └── ....					
├── user_profiles
│		├── 374136824.json
│		├── 937649414600101889.json
│   		└── ....
├── user_timeline_tweets
│		├── 374136824.json
│		├── 937649414600101889.json
│	   	└── ....
└── user_followers
│		├── 374136824.json
│		├── 937649414600101889.json
│	   	└── ....
└──user_following
        	├── 374136824.json
		├── 937649414600101889.json
	   	└── ....
```
**News Content**

`news content.json`:
This json includes all the meta information of the news articles collected using the provided news source URLs. This is a JSON object with attributes including:

 - `text` is the text of the body of the news article. 
 - `images` is a list of the URLs of all the images in the news article web page. 
 - `publish date`  indicate the date that news article is published.

**Social Context**

**`tweets` folder**:
This folder contains all tweets related to the news sample. This contains the tweet objects of the all the tweet ids provided in the tweet_ids attribute of the dataset csv. All the files in this folder are named as `<tweet_id>.json` . Each `<tweet_id>.json` file is a JSON file with format mentioned in [https://developer.twitter.com/en/docs/tweets/data-dictionary/overview/tweet-object.html](https://developer.twitter.com/en/docs/tweets/data-dictionary/overview/tweet-object.html).

**`retweets` folder**:
This folder contains the retweets of the all tweets posted sharing a particular news article. This folder contains files named as  `<tweet_id>.json` and it contains a array of the retweets for a particular tweets.  Each object int the retweet array have format mentioned in [https://developer.twitter.com/en/docs/tweets/post-and-engage/api-reference/get-statuses-retweets-id](https://developer.twitter.com/en/docs/tweets/post-and-engage/api-reference/get-statuses-retweets-id).

**`user_profiles` folder**:
This folder contains all the user profiles of the users posting tweets related to all news articles. This same folder is used for both datasources ( Politifact and GossipCop). It contains files named as `<user_id>.json` and have JSON formated mentioned in [https://developer.twitter.com/en/docs/tweets/data-dictionary/overview/user-object.html](https://developer.twitter.com/en/docs/tweets/data-dictionary/overview/user-object.html)

**`user_timeline_tweets` folder**:
This folder contains files representing the time line of tweets of users posting tweets related to fake and real news. All files in the folder are named as `<user_id>.json` and have JSON array of upto 200 recent tweets of the users. The files have format mentioned same as [https://developer.twitter.com/en/docs/tweets/timelines/api-reference/get-statuses-user_timeline.html](https://developer.twitter.com/en/docs/tweets/timelines/api-reference/get-statuses-user_timeline.html).

**`user_followers` folder**:
This folder contains all the user followers ids of the users posting tweets related to all news articles. This same folder is used for both datasources ( Politifact and GossipCop). It contains files named as `<user_id>.json` and have JSON data with `user_id` and `followers` attributes.

**`user_following` folder**:
This folder contains all the user following ids of the users posting tweets related to all news articles. This same folder is used for both datasources ( Politifact and GossipCop). It contains files named as `<user_id>.json` and have JSON data with `user_id` and `following` attributes.


## References
If you use this dataset, please cite the following papers:
~~~~
@article{shu2018fakenewsnet,
  title={FakeNewsNet: A Data Repository with News Content, Social Context and Dynamic Information for Studying Fake News on Social Media},
  author={Shu, Kai and  Mahudeswaran, Deepak and Wang, Suhang and Lee, Dongwon and Liu, Huan},
  journal={arXiv preprint arXiv:1809.01286},
  year={2018}
}
~~~~
~~~~
@article{shu2017fake,
  title={Fake News Detection on Social Media: A Data Mining Perspective},
  author={Shu, Kai and Sliva, Amy and Wang, Suhang and Tang, Jiliang and Liu, Huan},
  journal={ACM SIGKDD Explorations Newsletter},
  volume={19},
  number={1},
  pages={22--36},
  year={2017},
  publisher={ACM}
}
~~~~
~~~~
@article{shu2017exploiting,
  title={Exploiting Tri-Relationship for Fake News Detection},
  author={Shu, Kai and Wang, Suhang and Liu, Huan},
  journal={arXiv preprint arXiv:1712.07709},
  year={2017}
}
~~~~



[Fake News Detection on Social Media: A Data Mining Perspective]:<https://arxiv.org/abs/1708.01967>
[Exploiting Tri-Relationship for Fake News Detection]:<http://arxiv.org/abs/1712.07709>
[FakeNewsTracker]:<http://blogtrackers.fulton.asu.edu:3000>
[FakeNewsNet]:<https://arxiv.org/abs/1809.01286>

(C) 2019 Arizona Board of Regents on Behalf of ASU

