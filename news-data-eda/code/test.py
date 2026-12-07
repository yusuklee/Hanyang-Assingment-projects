import os
import requests



BEARER_TOKEN = os.environ["X_BEARER_TOKEN"]   # 토큰은 환경 변수로

res = requests.get(
        "https://api.x.com/2/tweets/1060708573590773761/retweeted_by",

        headers={
            "Authorization": "Bearer " + BEARER_TOKEN
        },

        params={

            "user.fields": "created_at,username,verified",


        }
    )
print(res.status_code)
print(res.text)

