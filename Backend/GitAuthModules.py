import requests
import json
import base64

def base64_to_utf8(base64_string):
    base64_bytes = base64_string.encode('utf-8')
    decoded_bytes = base64.b64decode(base64_bytes)
    utf8_string = decoded_bytes.decode('utf-8')
    return utf8_string
    
def utf8_to_base64(string):
    string_bytes = string.encode('utf-8')
    base64_bytes = base64.b64encode(string_bytes)
    base64_string = base64_bytes.decode('utf-8')
    return base64_string

headers = {
        'accept': 'application/json'
    }
    
def GetAuthToken(code, user_id):
    secret_file = open('client_secret', 'r')
    secret = json.load(fp=secret_file)
    
    endpoint = 'https://github.com/login/oauth/access_token'
    
    data = {'client_id': secret['client_id'],
            'client_secret': secret['client_secret'], 
            'code': code}
            
    response = requests.post(endpoint, data=data, headers=headers)
    
    response_data = response.json()
    
    token = {
    'user_id': str(user_id),
    'token': response_data['access_token']
    }
    
    token_string = json.dumps(token)
    
    token_base64 = utf8_to_base64(token_string)
    
    return token_base64
    
    
def GetUserData(user_auth_cookie):
    
    fp = open('logs', 'w')
    
    fp.write("All Good")
    
    cookie_string = base64_to_utf8(user_auth_cookie)
    cookie = json.loads(cookie_string)
    
    token = cookie['token']
    user_id = cookie['user_id']
    
    access_token = token
    access_token = 'token ' + access_token
    tokenheaders = {"Authorization": access_token}
    
    emailendpoint = 'https://api.github.com/user/emails'
    userendpoint = 'https://api.github.com/user'
    
    response = requests.get(url=emailendpoint, headers=tokenheaders)
    data = response.json()
    email = data[0]['email']
    
    response = requests.get(url=userendpoint, headers=tokenheaders)
    data = response.json()
    username = data['login']
    repos = data['public_repos']
    avatar = data['avatar_url']
    
    user_data = {
    'user_id': user_id,
    'email': email,
    'username': username,
    'repo_count': repos,
    'user_img': avatar
    }
    
    user_data_json = json.dumps(user_data)
    
    return user_data_json