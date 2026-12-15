# E-Voting System (C++ OOP project)

## Run (from this folder)
Linux/macOS: `g++ -std=c++17 -O2 main.cpp -o evote && ./evote`
Windows (MinGW): `g++ -std=c++17 -O2 main.cpp -o evote.exe -lws2_32` then `evote.exe`

Open http://localhost:8080 (admin page: http://localhost:8080/#admin)

## Demo data (resets on restart)
- Voters: VOTER001 to VOTER005, PIN 1234
- DEMO100 to DEMO111 have already voted (12 ballots)
- Admin password: Admin@123

## Demo script
1. Log in as VOTER001, enter the OTP, vote.
2. Try VOTER001 again: rejected.
3. Enter a wrong PIN 3 times for VOTER002: locked for 5 minutes.
4. Admin: show results, then tamper: the chain check fails.

## OOP concepts
| Concept | Where |
|---|---|
| Abstraction | `User` (pure virtual `role()`) |
| Inheritance | `Voter`, `Admin` |
| Polymorphism | `role()`, `maxAttempts()` |
| Encapsulation | private PIN hash, `Ledger` chain |
| Composition | `VotingSystem` owns elections and voters |
| More inheritance | `LokSabha`, `Assembly`, `Panchayat` extend `Election` |
| Exceptions | `VoteError` |

## Security
Salted, iterated SHA-256 PINs; OTP second step; expiring random session tokens; lockout; one vote per voter; ballots store no identity; hash-chained ledger; localhost only.

## Limits (say these in the viva)
This is a classroom prototype, not fit for a real election. No HTTPS, OTP is shown on screen instead of sent by SMS, data is in memory, the server handles one request at a time, an insider controlling the server could rewrite the whole chain, and remote voting cannot prevent someone pressuring a voter at home.
Have native speakers check the translations.

## GitHub Pages
Push these files to the `main` branch, set Settings > Pages > Source to "GitHub Actions", then run the workflow.
The Pages version runs entirely in the visitor's browser: each visitor has a separate copy of the data, a refresh resets it (including opening the admin page), and passwords and votes can be inspected or altered. Demo only.

Voice clips are pre-generated with espeak-ng (web/audio.js); rerun `python3 gen_audio.py` after changing text. `AuditLog : Observer` shows the Observer pattern.
