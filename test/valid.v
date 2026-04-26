module main

struct User {
    name string
    points int
}

fn (user User) score() int {
    return user.points
}

fn main() int {
    mut users := [User{name: 'sam', points: 1}, User{name: 'lee', points: 2}]
    users[0].points = users[0].score() + 4

    if (len(users) > 1) {
        println(users[1].score())
    }

    return users[0].points
}
