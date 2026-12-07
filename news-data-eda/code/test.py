import requests



BEARER_TOKEN = "AAAAAAAAAAAAAAAAAAAAAPdY9gEAAAAADxtwIY8%2Fkypf%2BhhFHk2pRLQXMEk%3DyxixUbeFovHemBDj7ka0NSkUk9HzoGtJEOlRLpLsd1iEz2hLYu"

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

