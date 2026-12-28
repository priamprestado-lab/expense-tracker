
const API = "";

document.addEventListener("DOMContentLoaded", () => {
    loadDashboard();
    loadTransactions();

    const form = document.getElementById("transactionForm");

    if (form) {
        form.addEventListener("submit", async (event) => {
            event.preventDefault();
            await addTransaction();
        });
    }
});

async function request(url, options = {}) {
    const response = await fetch(API + url, options);

    if (!response.ok) {
        throw new Error("Request failed: " + response.status);
    }

    return response.json();
}

function peso(amount) {
    return Number(amount || 0).toLocaleString("en-PH", {
        style: "currency",
        currency: "PHP"
    });
}

async function loadDashboard() {
    try {
        const data = await request("/api/summary");

        setText("totalIncome", peso(data.totalIncome));
        setText("totalExpenses", peso(data.totalExpenses));
        setText("remainingBalance", peso(data.balance));
        setText("monthlyBudget", peso(data.budget));
    } catch (error) {
        console.error(error);
    }
}

async function loadTransactions(search = "") {
    try {
        const url = search
            ? "/api/search?q=" + encodeURIComponent(search)
            : "/api/transactions";

        const transactions = await request(url);
        const list = document.getElementById("transactionList");

        if (!list) return;

        list.innerHTML = "";

        transactions.forEach(transaction => {
            const row = document.createElement("tr");

            const values = [
                transaction.date,
                transaction.type,
                transaction.category,
                peso(transaction.amount),
                transaction.description
            ];

            values.forEach(value => {
                const cell = document.createElement("td");
                cell.textContent = value ?? "";
                row.appendChild(cell);
            });

            const actionCell = document.createElement("td");
            const deleteButton = document.createElement("button");

            deleteButton.textContent = "Delete";
            deleteButton.addEventListener("click", () => {
                deleteTransaction(transaction.id);
            });

            actionCell.appendChild(deleteButton);
            row.appendChild(actionCell);
            list.appendChild(row);
        });

    } catch (error) {
        console.error(error);
    }
}

async function addTransaction() {
    const type = document.getElementById("type").value;
    const category = document.getElementById("category").value;
    const amount = document.getElementById("amount").value;
    const date = document.getElementById("date").value;
    const description = document.getElementById("description").value;

    if (!type || !category || !amount || !date) {
        alert("Please complete all required fields.");
        return;
    }

    if (Number(amount) <= 0) {
        alert("Please enter an amount greater than zero.");
        return;
    }

    const body = new URLSearchParams({
        type,
        category,
        amount,
        date,
        description
    });

    try {
        await request("/api/transaction", {
            method: "POST",
            headers: {
                "Content-Type": "application/x-www-form-urlencoded"
            },
            body: body.toString()
        });

        alert("Transaction added successfully!");

        document.getElementById("transactionForm").reset();

        await loadDashboard();
        await loadTransactions();

    } catch (error) {
        alert("Unable to add transaction. Check if the C++ server is running.");
        console.error(error);
    }
}

async function saveBudget() {
    const budget = document.getElementById("budgetInput").value;

    if (!budget || Number(budget) < 0) {
        alert("Please enter a valid budget.");
        return;
    }

    try {
        const body = new URLSearchParams({ budget });

        await request("/api/budget", {
            method: "POST",
            headers: {
                "Content-Type": "application/x-www-form-urlencoded"
            },
            body: body.toString()
        });

        alert("Budget saved successfully!");
        await loadDashboard();

    } catch (error) {
        alert("Unable to save budget.");
        console.error(error);
    }
}

async function deleteTransaction(id) {
    if (!confirm("Are you sure you want to delete this transaction?")) {
        return;
    }

    try {
        await request("/api/transaction/" + encodeURIComponent(id), {
            method: "DELETE"
        });

        alert("Transaction deleted.");

        await loadDashboard();
        await loadTransactions();

    } catch (error) {
        alert("Unable to delete transaction.");
        console.error(error);
    }
}

function searchTransaction() {
    const search = document.getElementById("searchInput").value;
    loadTransactions(search);
}

async function generateReport() {
    try {
        const data = await request("/api/summary");

        alert(
            "FINANCIAL REPORT\n\n" +
            "Total Income: " + peso(data.totalIncome) + "\n" +
            "Total Expenses: " + peso(data.totalExpenses) + "\n" +
            "Remaining Balance: " + peso(data.balance) + "\n" +
            "Monthly Budget: " + peso(data.budget)
        );

    } catch (error) {
        alert("Unable to generate report.");
        console.error(error);
    }
}

async function changeUser() {
    const username = prompt("Enter your username:");

    if (!username || !username.trim()) return;

    try {
        const body = new URLSearchParams({
            username: username.trim()
        });

        await request("/api/user", {
            method: "POST",
            headers: {
                "Content-Type": "application/x-www-form-urlencoded"
            },
            body: body.toString()
        });

        alert("User profile updated!");
        await loadDashboard();
        await loadTransactions();

    } catch (error) {
        alert("Unable to change user.");
        console.error(error);
    }
}

function setText(id, value) {
    const element = document.getElementById(id);
    if (element) element.textContent = value;
}
