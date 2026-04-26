module main

struct User {
    name string
    points int
}

fn (user User) score() int {
    return user.points
}

fn main() int {
    mut users := [User{name: 'a', points: 1}, User{name: 'b', points: 2}]
    users[0].missing = 3

    mut index := false
    users[index].points = 7

    return users[0].unknown()
}
