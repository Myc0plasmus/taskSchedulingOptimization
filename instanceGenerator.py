import argparse
import os
import random


def generate_instance(
    n,
    tau,
    break_len,
    p_range,
    d_slack_range
):
    if tau < p_range[1]:
        raise ValueError(
            f"Invalid instance:\n"
            f"tau = {tau}\n"
            f"largest p = {p_range[1]}\n\n"
            f"Jobs are non-preemptive, therefore "
            f"tau must be >= largest p."
        )
    
    p1 = [random.randint(*p_range) for _ in range(n)]
    p2 = [random.randint(*p_range) for _ in range(n)]

    total_work = sum(p1) + sum(p2)

    d = [
        random.randint(
            0,
            (total_work // n) + random.randint(*d_slack_range)
        )
        for _ in range(n)
    ]

    return p1, p2, d, tau, break_len


def write_instance(
    output_dir,
    idx,
    n,
    p1,
    p2,
    d,
    tau,
    break_len
):
    filename = os.path.join(output_dir, f"instance_{idx}.txt")

    with open(filename, "w") as f:
        f.write(f"JOBS {n}\n\n")

        f.write("P1\n")
        f.write(" ".join(map(str, p1)))
        f.write("\n\n")

        f.write("P2\n")
        f.write(" ".join(map(str, p2)))
        f.write("\n\n")

        f.write("D\n")
        f.write(" ".join(map(str, d)))
        f.write("\n\n")

        f.write("Tau\n")
        f.write(f"{tau}\n\n")

        f.write("Break_len\n")
        f.write(f"{break_len}\n")

    return filename


def main():
    parser = argparse.ArgumentParser(
        description="Flow-shop test instance generator"
    )

    #
    # Fixed values (override ranges)
    #
    parser.add_argument(
        "--jobs",
        type=int,
        help="Fixed number of jobs"
    )

    parser.add_argument(
        "--tau",
        type=int,
        help="Fixed tau value"
    )

    parser.add_argument(
        "--break_len",
        type=int,
        help="Fixed break length"
    )

    #
    # Random ranges
    #
    parser.add_argument("--jobs_min", type=int, default=5)
    parser.add_argument("--jobs_max", type=int, default=10)

    parser.add_argument("--tau_max", type=int, default=10)

    parser.add_argument("--break_min", type=int, default=1)
    parser.add_argument("--break_max", type=int, default=10)

    parser.add_argument("--p_min", type=int, default=1)
    parser.add_argument("--p_max", type=int, default=10)

    parser.add_argument("--d_slack_min", type=int, default=5)
    parser.add_argument("--d_slack_max", type=int, default=30)

    parser.add_argument(
        "--instances",
        type=int,
        default=1
    )

    parser.add_argument(
        "--output",
        type=str,
        required=True
    )

    args = parser.parse_args()

    os.makedirs(args.output, exist_ok=True)

    for i in range(args.instances):

        #
        # Number of jobs
        #
        if args.jobs is not None:
            n = args.jobs
        else:
            n = random.randint(
                args.jobs_min,
                args.jobs_max
            )

        #
        # Tau
        #
        if args.tau is not None:
            tau = args.tau
        else:
            tau = random.randint(
                args.p_max,
                args.p_max + args.tau_max
            )

        #
        # Break length
        #
        if args.break_len is not None:
            break_len = args.break_len
        else:
            break_len = random.randint(
                args.break_min,
                args.break_max
            )

        p1, p2, d, tau, break_len = generate_instance(
            n,
            tau,
            break_len,
            (args.p_min, args.p_max),
            (args.d_slack_min, args.d_slack_max)
        )

        filename = write_instance(
            args.output,
            i,
            n,
            p1,
            p2,
            d,
            tau,
            break_len
        )

        print(f"Generated {filename}")


if __name__ == "__main__":
    main()
