module main

struct User {
    name string
    points int
}

fn main() int {
    mut users := [User{name: 'a', points: 1}, User{name: 'b', points: 2}]
    if (users[0].points > 0 {
        return users[0].points
    }
}
