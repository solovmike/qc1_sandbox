#include <unistd.h>
#include <iostream>
#include <moteus.h>
#include <pi3hat_moteus_transport.h>
#include <chrono>
#include <optional>

std::optional<mjbots::moteus::Query::Result> FindServo(
    const std::vector<mjbots::moteus::CanFdFrame>& frames,
    int id) {
  for (auto it = frames.rbegin(); it != frames.rend(); ++it) {
    if (it->source ==id) {
      return mjbots::moteus::Query::Parse(it->data, it->size);
    }
  }
  return {};
}

int main()
{
	using namespace mjbots;

	pi3hat::Pi3HatMoteusFactory::Register();

	auto transport = moteus::Controller::MakeSingletonTransport({});

	size_t servo_count = 3;

	std::vector<std::shared_ptr<moteus::Controller>> controllers;

	for(size_t i = 1; i <= servo_count; ++i) {
		moteus::Controller::Options options;
		options.id = i;
		options.position_format.maximum_torque = mjbots::moteus::kFloat;
		options.position_format.kp_scale = mjbots::moteus::kFloat;
		options.position_format.kd_scale = mjbots::moteus::kFloat;
		options.position_format.ilimit_scale = mjbots::moteus::kFloat;
		options.position_format.feedforward_torque = mjbots::moteus::kFloat;

		
		controllers.push_back(std::make_shared<moteus::Controller>(options));
	}

	for(const auto &c : controllers) c->SetStop();

	std::vector<moteus::CanFdFrame> commands;
	std::vector<moteus::CanFdFrame> replies;

	moteus::PositionMode::Command cmd;

#if 1
	while (true) {
		using clock = std::chrono::steady_clock;	
		std::chrono::microseconds period;
		const auto start = clock::now();
		
		commands.clear();
		replies.clear();

		cmd.position = std::numeric_limits<double>::quiet_NaN();
		cmd.maximum_torque = 0.3;
		cmd.velocity = 0.0;
		cmd.kp_scale = 1.0;
		cmd.kd_scale = 1.0;
		cmd.ilimit_scale = 0.0;
		cmd.feedforward_torque = 0.0;

		for(const auto &c : controllers)
			commands.push_back(c->MakePosition(cmd));

		transport->BlockingCycle(
				commands.data(),
				commands.size(),
				&replies);

		auto maybe_servo1 = FindServo(replies, 1);
		auto maybe_servo2 = FindServo(replies, 3);
		
		const auto& v1 = *maybe_servo1;
		const auto& v2 = *maybe_servo2;

		static int status_count = 0;
		constexpr int kStatusPeriod = 10;

		status_count++;
		if (status_count > kStatusPeriod) {

		std::cout << period.count() << "\t";

		printf("Mode: %2d/%2d  position: %6.3f/%6.3f  temp: %4.1f/%4.1f  \r",
		     static_cast<int>(v1.mode), static_cast<int>(v2.mode),
		     v1.position, v2.position,
		     v1.temperature, v2.temperature);
		fflush(stdout);

		status_count = 0;
		}

		std::chrono::milliseconds delay{2};
		std::this_thread::sleep_until(start+delay);

		const auto end = clock::now();
		period = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
	}
#endif
}

