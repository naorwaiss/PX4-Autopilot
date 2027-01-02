/****************************************************************************
 *
 *   Copyright (c) 2025 PX4 Development Team. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *	notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *	notice, this list of conditions and the following disclaimer in
 *	the documentation and/or other materials provided with the
 *	distribution.
 * 3. Neither the name PX4 nor the names of its contributors may be
 *	used to endorse or promote products derived from this software
 *	without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING,
 * BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS
 * OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
 * AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
 * ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 *
 ****************************************************************************/

#include "MonoCameraSystem.hpp"

#include <gz/common/Console.hh>
#include <gz/plugin/Register.hh>

using namespace custom;

GZ_ADD_PLUGIN(
	MonoCameraSystem,
	gz::sim::System,
	MonoCameraSystem::ISystemConfigure,
	MonoCameraSystem::ISystemPostUpdate
)

void MonoCameraSystem::Configure(const gz::sim::Entity &, const std::shared_ptr<const sdf::Element> &sdf,
				 gz::sim::EntityComponentManager &, gz::sim::EventManager &)
{
	for (auto element = sdf->FindElement("camera"); element; element = element->GetNextElement("camera")) {
		const std::string name = element->Get<std::string>();
		auto camera = std::make_unique<Camera>();
		camera->color_topic = name + "/image_color";
		camera->publisher = camera->node.Advertise<gz::msgs::Image>(name + "/image");

		if (!camera->publisher) {
			gzerr << "MonoCameraSystem: cannot publish " << name << "/image" << std::endl;
			continue;
		}

		_cameras.push_back(std::move(camera));
	}
}

void MonoCameraSystem::PostUpdate(const gz::sim::UpdateInfo &info, const gz::sim::EntityComponentManager &)
{
	// Checking for listeners does not need to happen in every step
	if (info.iterations % 50 != 0) {
		return;
	}

	for (auto &camera : _cameras) {
		const bool wanted = camera->publisher.HasConnections();

		if (wanted && !camera->subscribed) {
			camera->subscribed = camera->node.Subscribe(camera->color_topic, &Camera::onImage, camera.get());

		} else if (!wanted && camera->subscribed) {
			camera->node.Unsubscribe(camera->color_topic);
			camera->subscribed = false;
		}
	}
}

void MonoCameraSystem::Camera::onImage(const gz::msgs::Image &color)
{
	const size_t pixels = static_cast<size_t>(color.width()) * color.height();

	if (color.pixel_format_type() != gz::msgs::PixelFormatType::RGB_INT8 || color.data().size() != pixels * 3) {
		gzwarn << "MonoCameraSystem: " << color_topic << " is not an RGB_INT8 image" << std::endl;
		return;
	}

	gz::msgs::Image mono;
	*mono.mutable_header() = color.header();
	mono.set_width(color.width());
	mono.set_height(color.height());
	mono.set_step(color.width());
	mono.set_pixel_format_type(gz::msgs::PixelFormatType::L_INT8);

	std::string &data = *mono.mutable_data();
	data.resize(pixels);

	const uint8_t *rgb = reinterpret_cast<const uint8_t *>(color.data().data());
	uint8_t *out = reinterpret_cast<uint8_t *>(&data[0]);

	// Rec. 601 brightness: 0.299 R + 0.587 G + 0.114 B
	for (size_t i = 0; i < pixels; i++) {
		out[i] = static_cast<uint8_t>((77 * rgb[3 * i] + 150 * rgb[3 * i + 1] + 29 * rgb[3 * i + 2]) >> 8);
	}

	publisher.Publish(mono);
}
