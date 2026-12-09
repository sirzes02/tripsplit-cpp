# 0012. Money in integer cents, expenses split in basis points

- Status: Accepted
- Date: 2026-12-09

## Context

Expenses are the first money in the API, and settlements and balances will be built on them. Money in floating point
(`double`, JSON decimals) cannot hold most cent values exactly, so sums drift and two clients can disagree on a total.
An expense is also split among participants, and a split rarely divides evenly: 10.01 in halves, 1.00 in thirds. If
each client rounds on its own, the shares stop adding up to the expense, and balances built on them never reach zero.

The iOS app already stores amounts in minor units and splits in basis points.

## Decision

We will store and send money as an integer number of minor units (`amountCents`, `int64_t`, SQLite `INTEGER`)
together with an ISO 4217 `currencyCode`; never `double`, never a decimal in JSON. The API does not convert between
currencies.

An expense is split in shares. The client says what part each participant owes in basis points (`shareBasisPoints`,
10000 = 100 %, adding up to 10000), and the server computes `amountOwedCents` (`ExpenseSplitter`): each share gets its
exact part rounded down, and the cents left over go one each to the shares that lost the most in the rounding, the
earlier one on a tie. The shares always add up to `amountCents` exactly. Any `amountOwedCents` sent by the client is
ignored.

Shares are part of the expense: they are written together in one transaction (`expense_shares`) and a `PUT` replaces
them all.

## Consequences

- Totals and balances are exact integer sums; every client shows the same numbers.
- Clients format amounts themselves (minor units per currency); the API stores what it gets.
- Splits by exact amounts ("Ana owes 3.00, Luis 7.01") must be sent as basis points; the server may move a cent.
- An expense's shares have no id or version of their own: they change only through their expense.
- A participant named by an expense cannot be removed (`409`) until the expense changes; deleting the trip still
  deletes everything.
