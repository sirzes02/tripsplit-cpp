# 0013. Settlements are recorded payments, not checked against debts

- Status: Accepted
- Date: 2026-12-09

## Context

Once a trip has expenses, participants owe each other money, and in the iOS app they settle it: "Luis paid Ana
50.00 COP", usually from the settle button of a computed debt. The API needs to store those payments so every client
sees the same history and, later, so balances (`GET /trips/{tripId}/balances`) can subtract them.

A settlement could be checked against the debts when it is created: refuse one larger than what is owed, or one
between two participants who owe each other nothing. But debts change with every expense that is added, edited or
deleted, so a check that passes today can be false tomorrow, and people also pay in rounded amounts, in advance, or in
another currency than the expense.

## Decision

We will store a settlement as a plain record of a payment: `fromParticipantId` paid `toParticipantId` `amountCents` in
`currencyCode` at `paidAt`, with an optional `note` (at most 200 characters; blank means none). It is a nested,
versioned, idempotent resource like expenses: `/api/v1/trips/{tripId}/settlements`.

The server only checks what is true of the payment itself: an amount and a currency as for expenses
(`shared/validation/Money`), two different participants, and both of them participants of the trip. It does not
compare the settlement with any debt; balances are computed from expenses and settlements when asked for.

## Consequences

- Clients can record any real payment, including partial payments, overpayments and payments made in advance.
- A balance can go past zero (someone paid more than they owed); the balances endpoint shows it as the opposite debt.
- Editing or deleting an expense never invalidates a settlement, so there is nothing to recompute or cascade.
- A participant named by a settlement cannot be removed (`409`), as with expenses; deleting the trip deletes its
  settlements.
- Amount and currency rules live in one place (`shared/validation/Money`), shared by expenses and settlements.
