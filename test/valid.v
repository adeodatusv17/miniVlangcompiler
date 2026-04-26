module main

struct User {
    name string
    points int
}

fn score(user User) int {
    return user.points
}

fn main() int {
    mut values := [1, 2, 3]
    values[0] = values[1] + 4

    if len(values) > 2 {
        values[2] = values[0]
    }

    println(values[0])
    return values[2]
}
