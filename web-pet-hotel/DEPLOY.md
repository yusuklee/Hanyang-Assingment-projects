# PAW SURE 배포

## 로컬 실행

```powershell
npm start
```

브라우저에서 엽니다.

```text
http://localhost:3000
```

## Render 배포

1. 이 폴더를 GitHub 저장소로 올립니다.
2. Render에서 `New` -> `Web Service`를 선택합니다.
3. GitHub 저장소를 연결합니다.
4. 설정값:
   - Runtime: `Node`
   - Build Command: 비워두거나 `npm install`
   - Start Command: `npm start`
5. 배포 후 Render가 제공하는 URL로 접속합니다.

## 주의

현재 로그인/예약 데이터는 서버 로컬 JSON 파일에 저장됩니다.
Render 무료 인스턴스에서는 재배포/재시작 시 데이터가 사라질 수 있습니다.
실서비스처럼 유지하려면 PostgreSQL, Supabase, MongoDB 같은 외부 DB로 바꾸는 게 맞습니다.
