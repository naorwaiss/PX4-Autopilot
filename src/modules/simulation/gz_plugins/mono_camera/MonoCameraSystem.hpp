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

/**
 * Makes monochrome images from color cameras.
 *
 * Gazebo can render a camera in the L8 format, but it converts each pixel one
 * by one. Four 1280 x 800 cameras at 20 Hz then run at about half of real time.
 * Rendering in color and converting here keeps real time.
 *
 * SDF, inside <model>:
 *   <plugin filename="libMonoCameraSystem.so" name="custom::MonoCameraSystem">
 *     <camera>apex7/cam0</camera>   (one line per camera)
 *   </plugin>
 *
 * Reads <camera>/image_color (RGB_INT8) and publishes <camera>/image (L_INT8)
 * with the same time stamp. The camera only renders while someone listens to
 * the mono image.
 */

#pragma once

#include <memory>
#include <string>
#include <vector>

#include <gz/msgs/image.pb.h>
#include <gz/sim/System.hh>
#include <gz/transport/Node.hh>

namespace custom
{
class MonoCameraSystem:
	public gz::sim::System,
	public gz::sim::ISystemConfigure,
	public gz::sim::ISystemPostUpdate
{
public:
	void Configure(const gz::sim::Entity &entity,
		       const std::shared_ptr<const sdf::Element> &sdf,
		       gz::sim::EntityComponentManager &ecm,
		       gz::sim::EventManager &event_manager) final;

	void PostUpdate(const gz::sim::UpdateInfo &info,
			const gz::sim::EntityComponentManager &ecm) final;

private:
	struct Camera {
		std::string color_topic;
		gz::transport::Node node;
		gz::transport::Node::Publisher publisher;
		bool subscribed{false};

		void onImage(const gz::msgs::Image &color);
	};

	std::vector<std::unique_ptr<Camera>> _cameras;
};
} // end namespace custom
