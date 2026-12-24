# The shared leaderboard

A small program on Cloudflare's free plan that keeps everyone's records. The web
version of the game works without it; it just shows each player their own records.

## Turning it on (once)

1. Make a free account at [cloudflare.com](https://dash.cloudflare.com/sign-up).
2. In Cloudflare, create a Worker from a GitHub repository (Workers & Pages > Create)
   and pick this one. Set the **root directory** to `scores`; the deploy command stays
   `npx wrangler deploy`. Cloudflare makes the database by itself on the first deploy.
3. In the new Worker's settings, add a **secret** named `ADMIN_PASSWORD`, 12 characters
   or longer. Without it nobody can remove scores, you included.
4. Copy the Worker's address (it ends in `workers.dev`) into `web/config.js`.

## Removing a score

Open the Worker's address with `/admin` at the end and type the password. **Remove**
takes away one score. **Remove all from this player** clears everything sent from
that player's browser.

## What it accepts

Initials the game can write, and scores inside loose limits (`LIMITS` in
`src/index.js`). A determined person can still fake a believable score: the game runs
on the player's own computer. A short list of rude initials turns into `---`.

It stores the initials, the score, the date and a random number per browser. Each
season board shows the ten best, one row per player and initials; each track shows
its holder.

## Trying it on your own computer

`npm install && npx wrangler dev` in this folder. `tools/web_test.mjs` checks the
rules without Cloudflare.
